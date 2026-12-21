// Little Microbe - interactive Petri dish controlled with hand gestures.
// openFrameworks + ofxTensorFlow2. Starting point: HandTracker by ZKM | Hertz-Lab
// (Dan Wilcox), BSD Simplified License, see LICENSE.txt.

#include "ofMain.h"
#include "ofApp.h"

// Entry point: opens a 1280x720 window and runs the app.
int main() {
    ofSetupOpenGL(1280, 720, OF_WINDOW);
    ofRunApp(new ofApp());
}
