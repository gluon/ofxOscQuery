#pragma once

#include "ofMain.h"
#include "ofxOscQueryServer.h"
#include "Panel.h"

// Two gratings, and the moire between them.
struct Grating {
	ofParameterGroup parameters;
	ofParameter<float> spacing, weight, angle;
	ofParameter<bool> rings, drift;

	void setup(const std::string & name, float space, float turn, bool round);
	void update();
	void draw(glm::vec2 centre, float reach, float scale) const;

private:
	float phase = 0;
};

class ofApp : public ofBaseApp {
public:
	void setup() override;
	void update() override;
	void draw() override;
	void keyPressed(int key) override;

	ofParameterGroup parameters;
	Grating a, b;
	ofParameterGroup view;
	ofParameter<glm::vec2> centre;
	ofParameter<bool> invert;
	ofReadOnlyParameter<int, ofApp> fps; // clients read it, only this class writes it

	Panel panel;
	ofxOscQueryServer oscQuery;
};
