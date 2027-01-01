# Two clients of an app that runs: what one writes in one bundle reaches the other in one bundle.
#   pip install websockets; python3 pair.py [HTTP port]
import json, struct, sys, time, urllib.request
from websockets.sync.client import connect

port = int(sys.argv[1]) if len(sys.argv) > 1 else 5678
get = lambda path: json.load(urllib.request.urlopen(f"http://127.0.0.1:{port}{path}", timeout=5))
first = lambda v: v[0] if isinstance(v, list) else v
padded = lambda b: b + b"\0" * (4 - len(b) % 4)


def floats(node):
    for child in node.get("CONTENTS", {}).values():
        yield from floats(child)
    if node.get("TYPE") == "f" and node.get("ACCESS") == 3 and "MAX" in node.get("RANGE", [{}])[0]:
        yield node["FULL_PATH"], node["RANGE"][0]["MIN"], node["RANGE"][0]["MAX"], node.get("CLIPMODE")


def message(address, value):
    return padded(address.encode()) + padded(b",f") + struct.pack(">f", value)


def messages(frame):
    if not frame.startswith(b"#bundle\0"):
        return [frame]
    found, at = [], 16
    while at < len(frame):
        size = struct.unpack(">i", frame[at:at + 4])[0]
        found.append(frame[at + 4:at + 4 + size])
        at += 4 + size
    return found


def heard(client):                                      # until nothing comes for half a second
    frames = []
    try:
        while True:
            frames.append(client.recv(timeout=.5))
    except TimeoutError:
        return [f for f in frames if isinstance(f, bytes)]


def check(what, good):
    print(("PASS  " if good else "FAIL  ") + what, flush=True)
    if not good:
        sys.exit(1)


def quarter(low, high, now):                            # a value in the range that is not the one held
    return low + (high - low) * (.25 if abs(now - (low + (high - low) * .25)) > 1e-3 else .5)


three = list(floats(get("/")))[:3]
check("three floats to write: " + ", ".join(t[0] for t in three), len(three) == 3)
url = f"ws://127.0.0.1:{port}"
with connect(url) as writer, connect(url) as other:
    for client in (writer, other):
        for address, *_ in three:
            client.send(json.dumps({"COMMAND": "LISTEN", "DATA": address}))
    heard(writer), heard(other)
    sent = [message(a, quarter(low, high, first(get(a)["VALUE"]))) for a, low, high, _ in three]
    writer.send(b"#bundle\0" + struct.pack(">Q", 1) + b"".join(struct.pack(">i", len(m)) + m for m in sent))
    frames = heard(other)
    print(f"      the other client got {len(frames)} message(s)")
    check("the other client gets them in one bundle, in order", len(frames) == 1 and messages(frames[0]) == sent)
    check("the writer gets nothing back", not heard(writer))
    address, low, high, mode = three[0]
    if mode == "both":                                  # with no CLIPMODE the range is an indication: nothing to keep to
        writer.send(json.dumps({address: high * 5}))
        time.sleep(.5)
        check("a value written as JSON keeps to its range", abs(first(get(address)["VALUE"]) - high) < 1e-3)
