#include "ofApp.h"

int main() {
	ofGLFWWindowSettings settings;
	settings.setSize(1100, 760);
	settings.title = "ofxOscQuery";
	settings.numSamples = 8;
	ofCreateWindow(settings);
	ofRunApp(std::make_shared<ofApp>());
	return ofRunMainLoop();
}
