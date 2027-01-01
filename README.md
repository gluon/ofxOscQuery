# ofxOscQuery

![The example faders: a moiré of two gratings, and below it a panel of faders, buttons and an XY pad built from the parameters. The fader in orange has just been moved from the network.](example-faders/faders.png)

Your `ofParameter`s on the network: any OSCQuery client finds the app, shows its parameters, changes them, and follows them as they move.

Created by Pía Baltazar in 2018 ([bltzr/ofxOscQuery](https://github.com/bltzr/ofxOscQuery)). Brought to openFrameworks 0.12 and maintained by Julien Bayle ([Structure Void](https://structure-void.com)) since 2026.

## Introduction

This addon makes an openFrameworks app an [OSCQuery](https://github.com/Vidvox/OSCQueryProposal) server: all of your `ofParameter`s and `ofParameterGroup`s become a tree of OSC addresses, with their types, ranges and values. A client reads the tree, writes to it, and listens to the values it chooses.

It is a wrapper for [libossia](https://github.com/ossia/libossia), through its C++98 API, and follows the OSCQuery specification rather than ossia's own dialect.

Here is [a video showing the addon in use with two other apps (VDMX and Vezér)](https://vimeo.com/288203374), made in 2018.

This addon works in a similar way to ofxOscParameterSync from the ofxOsc addon: 
* declare an ofxOscQueryServer in your ofApp, 
* set it up by attaching it to an *ofParameterGroup*, and declaring OSC and WS ports. 
* All children *ofParameter*s and *ofParameterGroup*s will then be scanned recursively, exposed to the OSCQuery protocol
* libossia will manage all network communication and queries from then on.
* supplementary OSCQuery attributes can be set on the nodes attached to *ofParameter*s and *ofParameterGroup*s

The groups are read once, in `setup()`. A parameter added to a group later is not published yet (see the Roadmap), and a published one must stay in its group as long as the server runs.

Here is [a video showing how to add OSCQuery support to one of openFrameworks' own examples](https://vimeo.com/288202877), made in 2018.

This is all demonstrated in **example-singleServer**. The attributes are documented in the source, in `ofxOssiaNode.h`.

Several Servers can be set up in the same ofApp by attaching them to several *ofParameterGroup*s (see **example-twoServers**).

**example-faders** builds a panel of faders, buttons and XY pads from the parameters by itself, with no other addon. Its `src/Panel.h` is one file, to copy into your own app: `panel.setup(parameters)` in `setup()`, `panel.draw()` at the end of `draw()`.

## Installation

1. Download `ofxOscQuery.zip` from the [releases](https://github.com/gluon/ofxOscQuery/releases): it holds libossia, compiled for macOS (Apple Silicon and Intel) and Linux x64. For Windows, build it from [gluon/libossia](https://github.com/gluon/libossia).
2. Unzip it, and move the `ofxOscQuery` folder to the `addons` folder of openFrameworks.
3. Make a project from **example-faders** with the project generator, and run it: the panel is on screen, and `http://localhost:5678/` shows its parameters.

## OSCQuery Clients

Several client examples are provided in the **example-singleServer** folder: for pure-data, Max, and with a simple html example.

To see the parameters of the app as JSON, open [http://localhost:5678/](http://localhost:5678/) in a browser, or the address of the computer and the port of the server.

To browse them and change them:
- [OSCQuery Inspector](https://github.com/gluon/oscq-inspector)
- [OSCQuery Browser](https://docs.vidvox.net/freebies_oscquery_browser.html) by Vidvox, for macOS

To drive the app in time, with a sequencer that supports OSCQuery:
- [ossia score](https://ossia.io)
- [Chataigne](https://benjamin.kuperberg.fr/chataigne/en)
- [Vezér](https://imimot.com/vezer/), for macOS

## Compatibility

* Works with openFrameworks 0.12.1, run on macOS (Apple Silicon) and Linux; Windows is not tried yet. For 0.9.8 and 0.10, see the releases of [bltzr/ofxOscQuery](https://github.com/bltzr/ofxOscQuery/releases)
* For a Raspberry Pi or for Windows, build libossia from [gluon/libossia](https://github.com/gluon/libossia) first. Neither is tried yet: issues and pull requests are welcome.

## Web pages

A page of another site, open in a browser of this computer or of its network, is refused: it neither reads the parameters nor changes them. Programs, and pages of this computer and of its local network, are answered. There is no password: every device of the network can write.

## Dependencies 

A compiled version of [libossia](https://github.com/ossia/libossia) is included in the release: the commit of [gluon/libossia](https://github.com/gluon/libossia) named in `libs/ossia/SOURCE.txt`, LGPL-3.0. 

## Roadmap

- the tree follows the groups: a parameter or a group added while the app runs is published, and one that is removed leaves the tree

## Version history

### Version 1.1.2 (01/2027)
- values that a client writes in one bundle reach the other clients in one bundle, in the order written; they came one by one, and a client that does not read OSC bundles no longer gets them; a parameter of several numbers (`glm::vec2`, a color) still travels alone, and cuts the bundle
- on Linux, an app that had run for long on a busy computer could take seconds to close
- libossia 2.1.0+prism.30

### Version 1.1.1 (12/2026)
- libossia 2.1.0+prism.28. Nothing changes on macOS and Linux; on Windows, where the addon is not tried yet, an app given a port already taken gets an error, where two apps shared it

### Version 1.1.0 (12/2026)
- builds with openFrameworks 0.12
- values received are given on the app's thread, no longer on the network's
- `glm::vec2`, `vec3`, `vec4` and read-only parameters are published
- a parameter of a type it does not know no longer hides those that follow it in its group
- a value that is not a number no longer makes the tree unreadable
- what a client writes reaches the other clients
- a web page of another site is refused
- **example-faders**, a panel that builds itself from the parameters

### Version 1.0 (09/2018):
Operational version, complying with the official OSC Query specs.
- updated with the final 1.0 version of the OSC Query specifications
- updated for of 0.10
- methods have been added to manage OSC Query Attributes 
- the `findNode` method has been replaced by subscripting 

## version 0.9.8 (09/2018)
Legacy release for openframworks 0.9.8 - Same as version 1.0, except that it will build in 0.9.8 
    
### Version 0.1 (04/2018):
Initial version of the addon, with only basic functionality

