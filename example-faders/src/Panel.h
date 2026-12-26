#pragma once

#include "ofMain.h"

// Faders, buttons and XY pads for an ofParameterGroup, in a strip at the bottom of the window.
// White is the value. Orange is a value that came from elsewhere: an OSCQuery client, or the code.
//
//   drag           set                  shift + drag    set finely
//   double click   first value again    h               hide or show

class Panel {
public:
	float height = 236;

	void setup(ofParameterGroup & group) {
		blocks.clear();
		collect(group, "");
		load();
		listeners.push(ofEvents().update.newListener([this](ofEventArgs &) { update(); }));
		listeners.push(ofEvents().mousePressed.newListener([this](ofMouseEventArgs & m) { return press(m); }, OF_EVENT_ORDER_BEFORE_APP));
		listeners.push(ofEvents().mouseDragged.newListener([this](ofMouseEventArgs & m) { return drag(m); }, OF_EVENT_ORDER_BEFORE_APP));
		listeners.push(ofEvents().mouseReleased.newListener([this](ofMouseEventArgs &) { held = nullptr; }, OF_EVENT_ORDER_BEFORE_APP));
		listeners.push(ofEvents().keyPressed.newListener([this](ofKeyEventArgs & k) { if (k.key == 'h') visible = !visible; }));
	}

	// Pixels for one point: 2 on a Retina screen
	static float scale() {
		auto window = dynamic_cast<ofAppGLFWWindow *>(ofGetWindowPtr());
		return window ? window->getPixelScreenCoordScale() : 1;
	}

	float top() const { return visible ? ofGetHeight() / s - height : ofGetHeight() / s; }

	void draw() {
		if (!visible) return;
		if (s != scale()) load();
		layout();
		ofPushStyle();
		ofPushMatrix();
		ofScale(s, s);
		ofDisableAntiAliasing();
		box({ 0, top(), ofGetWidth() / s, height }, black, true);
		box({ 0, top(), ofGetWidth() / s, 1 }, grey, true);
		for (auto & block : blocks) {
			write(ofToUpper(block.name), block.x, top() + 26, light);
			for (auto & c : block.controls) c->draw(*this, c.get() == held || (!held && c->area.inside(mouse())));
		}
		ofPopMatrix();
		ofPopStyle();
	}

private:
	const ofColor black { 0 }, grey { 70 }, light { 150 }, white { 255 }, signal { 255, 90, 0 };

	struct Control {
		std::string name;
		ofRectangle area;
		float width = 0, changed = -10;
		virtual ~Control() = default;
		virtual bool moved() = 0; // true when the value is not the one this panel set
		virtual void set(glm::vec2 at, bool pressed) = 0; // 0 to 1 in the area, from the bottom left
		virtual glm::vec2 get() const = 0;
		virtual void reset() = 0;
		virtual void draw(Panel & p, bool hover) = 0;
		ofColor ink(Panel & p) const { return p.signal.getLerped(p.white, ofClamp((ofGetElapsedTimef() - changed - .25f) * 3, 0, 1)); }
	};

	template <typename T>
	struct Of : Control {
		ofParameter<T> value;
		T last, first;
		explicit Of(ofParameter<T> p) : value(p), last(p.get()), first(p.get()) { this->name = p.getName(); }
		bool moved() override {
			if (value.get() == last) return false;
			last = value.get();
			return true;
		}
		void put(T v) {
			value = v;
			last = value.get();
		}
		void reset() override { put(first); }
	};

	template <typename T>
	struct Fader : Of<T> {
		explicit Fader(ofParameter<T> p) : Of<T>(p) { this->width = 58; }
		float at(float v) const { return ofMap(v, this->value.getMin(), this->value.getMax(), 0, 1, true); }
		glm::vec2 get() const override { return { 0, at(this->value.get()) }; }
		void set(glm::vec2 to, bool) override {
			float v = ofLerp(this->value.getMin(), this->value.getMax(), ofClamp(to.y, 0, 1));
			this->put(std::is_integral<T>::value ? T(std::round(v)) : T(v));
		}
		void draw(Panel & p, bool hover) override {
			const auto & a = this->area;
			// the bar starts at zero when the range goes through it
			float zero = at(0), now = at(this->value.get());
			float low = std::min(zero, now), high = std::max(zero, now);
			p.box({ a.x, a.getBottom() - high * a.height, a.width, (high - low) * a.height }, p.dim, true);
			p.box({ a.x, std::round(a.getBottom() - now * (a.height - 4) - 4), a.width, 4 }, this->ink(p), true);
			p.box(a, hover ? p.light : p.grey, false);
			p.write(number(), a.x, a.getBottom() + 20, this->ink(p));
			p.write(this->name, a.x, a.getBottom() + 36, p.light);
		}
		std::string number() const {
			if (std::is_integral<T>::value) return ofToString(this->value.get());
			return ofToString(this->value.get(), this->value.getMax() - this->value.getMin() > 20 ? 1 : 2);
		}
	};

	struct Button : Of<bool> {
		explicit Button(ofParameter<bool> p) : Of<bool>(p) { width = 104; }
		glm::vec2 get() const override { return { 0, 0 }; }
		void set(glm::vec2, bool pressed) override { if (pressed) put(!value.get()); }
		void reset() override { put(!value.get()); } // the second click of two is a click
		void draw(Panel & p, bool hover) override {
			if (value.get()) p.box(area, ink(p), true);
			else p.box(area, hover ? p.light : ofGetElapsedTimef() - changed < .5f ? p.signal : p.grey, false);
			p.write(name, area.x + 12, area.getCenter().y + 4, value.get() ? p.black : p.white);
		}
	};

	template <typename T>
	struct Pad : Of<T> {
		explicit Pad(ofParameter<T> p) : Of<T>(p) { this->width = 140; }
		glm::vec2 get() const override {
			T v = this->value.get(), a = this->value.getMin(), b = this->value.getMax();
			return { ofMap(v.x, a.x, b.x, 0, 1, true), ofMap(v.y, a.y, b.y, 1, 0, true) };
		}
		void set(glm::vec2 to, bool) override {
			T a = this->value.getMin(), b = this->value.getMax();
			this->put(T(ofLerp(a.x, b.x, ofClamp(to.x, 0, 1)), ofLerp(b.y, a.y, ofClamp(to.y, 0, 1))));
		}
		void draw(Panel & p, bool hover) override {
			const auto & a = this->area;
			auto at = get();
			float x = std::round(a.x + at.x * a.width), y = std::round(a.getBottom() - at.y * a.height);
			p.box({ x, a.y, 1, a.height }, p.dim, true);
			p.box({ a.x, y, a.width, 1 }, p.dim, true);
			p.box({ ofClamp(x - 5, a.x, a.getRight() - 10), ofClamp(y - 5, a.y, a.getBottom() - 10), 10, 10 }, this->ink(p), true);
			p.box(a, hover ? p.light : p.grey, false);
			p.write(ofToString(this->value.get().x, 2) + " " + ofToString(this->value.get().y, 2), a.x, a.getBottom() + 20, this->ink(p));
			p.write(this->name, a.x, a.getBottom() + 36, p.light);
		}
	};

	struct Block {
		std::string name;
		float x = 0;
		std::vector<std::unique_ptr<Control>> controls;
	};

	const ofColor dim { 60 };
	std::vector<Block> blocks;
	Control * held = nullptr;
	glm::vec2 grabbed, from;
	float s = 0, clicked = -1;
	bool visible = true;
	ofTrueTypeFont font;
	ofEventListeners listeners;

	template <typename T>
	static bool is(ofAbstractParameter & p) { return p.valueType() == typeid(T).name(); }

	// One block for each group, in order. What has no control here (a text, a read-only value) is left out.
	void collect(ofParameterGroup & group, const std::string & name) {
		size_t mine = blocks.size();
		blocks.emplace_back();
		blocks[mine].name = name;
		auto add = [&](Control * c) { blocks[mine].controls.emplace_back(c); };
		for (size_t i = 0; i < group.size(); i++) {
			auto & p = group.get(i);
			if (p.type() == typeid(ofParameterGroup).name()) collect(group.getGroup(i), p.getName());
			else if (p.isReadOnly()) continue;
			else if (is<float>(p)) add(new Fader<float>(p.cast<float>()));
			else if (is<int>(p)) add(new Fader<int>(p.cast<int>()));
			else if (is<bool>(p)) add(new Button(p.cast<bool>()));
			else if (is<glm::vec2>(p)) add(new Pad<glm::vec2>(p.cast<glm::vec2>()));
			else if (is<ofVec2f>(p)) add(new Pad<ofVec2f>(p.cast<ofVec2f>()));
		}
		if (blocks[mine].controls.empty()) blocks.erase(blocks.begin() + mine);
	}

	void layout() {
		const float y = top() + 40, tall = height - 40 - 52;
		float x = 24;
		for (auto & block : blocks) {
			block.x = x;
			int row = 0;
			for (auto & c : block.controls) {
				if (dynamic_cast<Button *>(c.get())) { // buttons go in columns of three
					float h = (tall - 16) / 3;
					c->area.set(x, y + row * (h + 8), c->width, h);
					if (++row == 3) { row = 0; x += c->width + 14; }
				} else {
					if (row) { row = 0; x += 104 + 14; }
					c->area.set(x, y, c->width, tall);
					x += c->width + 14;
				}
			}
			if (row) x += 104 + 14;
			x += 22;
		}
	}

	void load() {
		s = scale();
		ofTrueTypeFontSettings f(OF_TTF_MONO, std::round(11 * s));
		f.dpi = 72;
		f.antialiased = true;
		f.addRanges(ofAlphabet::Latin);
		font.load(f);
	}

	void update() {
		for (auto & block : blocks)
			for (auto & c : block.controls)
				if (c->moved()) c->changed = ofGetElapsedTimef();
	}

	glm::vec2 mouse() const { return glm::vec2(ofGetMouseX(), ofGetMouseY()) / s; }

	bool press(ofMouseEventArgs & m) {
		if (!visible || m.y / s < top()) return false;
		glm::vec2 at = glm::vec2(m) / s;
		for (auto & block : blocks)
			for (auto & c : block.controls) {
				if (!c->area.inside(at)) continue;
				bool twice = held == nullptr && last == c.get() && ofGetElapsedTimef() - clicked < .3f;
				clicked = ofGetElapsedTimef();
				last = held = c.get();
				if (twice) { c->reset(); held = nullptr; return true; }
				if (!ofGetKeyPressed(OF_KEY_SHIFT)) c->set(inside(*c, at), true);
				grabbed = at;
				from = c->get();
				return true;
			}
		return true;
	}

	bool drag(ofMouseEventArgs & m) {
		if (!held) return false;
		glm::vec2 at = glm::vec2(m) / s;
		if (ofGetKeyPressed(OF_KEY_SHIFT)) {
			auto by = (at - grabbed) / glm::vec2(held->area.width, -held->area.height) * .1f;
			held->set(from + by, false);
		} else {
			held->set(inside(*held, at), false);
			grabbed = at;
			from = held->get();
		}
		return true;
	}

	static glm::vec2 inside(const Control & c, glm::vec2 at) {
		return { (at.x - c.area.x) / c.area.width, (c.area.getBottom() - at.y) / c.area.height };
	}

	void box(ofRectangle r, ofColor c, bool full) {
		ofSetColor(c);
		ofFill();
		if (full) { ofDrawRectangle(r); return; }
		ofDrawRectangle(r.x, r.y, r.width, 1);
		ofDrawRectangle(r.x, r.getBottom() - 1, r.width, 1);
		ofDrawRectangle(r.x, r.y, 1, r.height);
		ofDrawRectangle(r.getRight() - 1, r.y, 1, r.height);
	}

	void write(const std::string & text, float x, float y, ofColor c) {
		ofSetColor(c);
		ofPushMatrix();
		ofScale(1 / s, 1 / s); // letters are drawn at the size of the screen's pixels
		font.drawString(text, std::round(x * s), std::round(y * s));
		ofPopMatrix();
	}

	Control * last = nullptr;
};
