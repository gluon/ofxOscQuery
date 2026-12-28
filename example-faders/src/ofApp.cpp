#include "ofApp.h"

void Grating::setup(const std::string & name, float space, float turn, bool round) {
	parameters.setName(name);
	parameters.add(spacing.set("spacing", space, 6, 60));
	parameters.add(weight.set("weight", .5, 0, 1));
	parameters.add(angle.set("angle", turn, -90, 90));
	parameters.add(rings.set("rings", round));
	parameters.add(drift.set("drift", true));
}

void Grating::update() {
	if (drift) phase = std::fmod(phase + ofGetLastFrameTime() * .25f, 1.f);
}

// Lines or rings that turn black into white, and white into black
void Grating::draw(glm::vec2 centre, float reach, float scale) const {
	const float step = spacing * scale, thick = step * weight;
	const int count = reach / step + 1;
	if (thick <= 0) return;
	ofPushMatrix();
	ofTranslate(centre);
	ofRotateDeg(angle);
	ofMesh mesh;
	mesh.setMode(OF_PRIMITIVE_TRIANGLES);
	auto quad = [&](glm::vec2 p, glm::vec2 q, glm::vec2 r, glm::vec2 t) {
		for (auto v : { p, q, r, p, r, t }) mesh.addVertex({ v, 0 });
	};
	if (rings) {
		const int sides = 180;
		for (int i = 0; i < count; i++) {
			float in = (i + phase) * step, out = in + thick;
			for (int k = 0; k < sides; k++) {
				glm::vec2 u(std::cos(TWO_PI * k / sides), std::sin(TWO_PI * k / sides));
				glm::vec2 v(std::cos(TWO_PI * (k + 1) / sides), std::sin(TWO_PI * (k + 1) / sides));
				quad(u * in, u * out, v * out, v * in);
			}
		}
	} else {
		for (int i = -count; i < count; i++) {
			float x = (i + phase) * step;
			quad({ x, -reach }, { x + thick, -reach }, { x + thick, reach }, { x, reach });
		}
	}
	mesh.draw();
	ofPopMatrix();
}

void ofApp::setup() {
	ofBackground(0);
	ofSetVerticalSync(true);

	// Ordinary ofParameters, in groups
	a.setup("a", 16, 4, false);
	b.setup("b", 17, -3, false);
	view.setName("view");
	view.add(centre.set("centre", { .5, .5 }, { 0, 0 }, { 1, 1 }));
	view.add(invert.set("invert", false));
	view.add(fps.set("fps", 0, 0, 240));
	parameters.setName("moire");
	parameters.add(a.parameters, b.parameters, view);

	// A panel to change them by hand
	panel.setup(parameters);

	// And the one line that publishes them: any OSCQuery client now finds them on the network,
	// changes them, and follows them. OSC on port 1234, HTTP and WebSocket on port 5678.
	oscQuery.setup(parameters);

	// What else a client may want to know
	oscQuery[a.angle].setDescription("Angle of the first grating, in degrees");
	oscQuery[b.angle].setDescription("Angle of the second grating, in degrees");
	oscQuery[centre].setDescription("Centre of the gratings, from the top left of the picture");
}

void ofApp::update() {
	a.update();
	b.update();
	if (ofGetFrameNum() % 30 == 0) fps = std::round(ofGetFrameRate());
}

void ofApp::draw() {
	const float scale = Panel::scale(), width = ofGetWidth(), height = panel.top() * scale;
	const float reach = std::hypot(width, height);
	const glm::vec2 at = centre.get() * glm::vec2(width, height);

	ofPushStyle();
	ofFill();
	ofSetColor(255);
	ofEnableBlendMode(OF_BLENDMODE_ALPHA);
	if (invert) ofDrawRectangle(0, 0, width, height);
	glBlendFunc(GL_ONE_MINUS_DST_COLOR, GL_ONE_MINUS_SRC_COLOR);
	a.draw(at, reach, scale);
	b.draw(at, reach, scale);
	ofEnableBlendMode(OF_BLENDMODE_ALPHA);
	ofPopStyle();

	panel.draw();
}

void ofApp::keyPressed(int key) {
	if (key == 'f') ofToggleFullscreen();
}
