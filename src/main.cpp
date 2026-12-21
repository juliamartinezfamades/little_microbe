// Little Microbe - interactive Petri dish controlled with hand gestures.
// openFrameworks + ofxTensorFlow2. Starting point: HandTracker by ZKM | Hertz-Lab
// (Dan Wilcox), BSD Simplified License, see LICENSE.txt.
//
// USE OF GENERATIVE AI
// We used Claude (Anthropic) to help us set up the project, build its basic
// structure and work on different functions, mostly the parts involving
// mathematical calculations. The creative decisions are ours. We have reviewed
// all the code and we understand everything we are submitting.
#include "ofMain.h"
#include "ofApp.h"

// Entry point: opens a 1280x720 window and runs the app.
int main() {
    ofSetupOpenGL(1280, 720, OF_WINDOW);
    ofRunApp(new ofApp());
}
