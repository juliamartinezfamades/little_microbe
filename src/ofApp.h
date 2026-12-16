#pragma once

#include <atomic>

#include "ofMain.h"
#include "ofxTensorFlow2.h"
#include "Ecosystem.h"
#include "Hand.h"

class ofApp : public ofBaseApp {

    public:
        void setup();
        void update();
        void draw();
        void exit();
        void audioOut(ofSoundBuffer & buffer);

        void keyPressed(int key);
        void keyReleased(int key);

        Ecosystem ecosystem;
        ofShader shader;
        ofMesh background;
        void drawColony(const Colony & c);
        void drawBalls(const std::vector<Ball> & balls, float radius, float reach, float color, float seed);
        glm::vec3 getColor(float color);

        Gesture gesture = Gesture::None;
        Gesture lastSeen = Gesture::None;
        int timesSeen = 0;
        Gesture keyGesture = Gesture::None;
        glm::vec2 handPos = {0, 0};
        void updateHand();
        Gesture detectGesture();

        ofxTF2::ThreadedModel model;
        bool modelLoaded = false;
        bool newInput = false;
        cppflow::tensor input;
        Hand hand;
        const float nnSize = 224;

        ofVideoGrabber camera;

        ofSoundStream soundStream;
        std::atomic<float> targetVolume[Ecosystem::SPECIES] = {};
        std::atomic<float> targetPitch[Ecosystem::SPECIES] = {};
        std::atomic<float> targetPulse[Ecosystem::SPECIES] = {};
        float volume[Ecosystem::SPECIES] = {};
        float pitch[Ecosystem::SPECIES] = {110, 220, 330};
        float phase[Ecosystem::SPECIES] = {};
        float pulsePhase[Ecosystem::SPECIES] = {};
        std::atomic<bool> mute{false};

        bool showInfo = true;
};
