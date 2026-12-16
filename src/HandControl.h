#pragma once

#include "ofMain.h"
#include "ofxTensorFlow2.h"
#include "Ecosystem.h"
#include "Hand.h"

class HandControl {

    public:
        Gesture gesture = Gesture::None;
        glm::vec2 pos = {0, 0};
        float score = 0;
        Hand hand;

        void setup() {
            camera.setup(640, 480);
            modelLoaded = model.load("model");
            if(!modelLoaded) {
                ofLogError("LittleMicrobe") << "hand model not found in bin/data/model";
                return;
            }
            model.setup({"input_1"}, {"Identity", "Identity_1", "Identity_2"});
            model.setIdleTime(16);
            model.startThread();
        }

        void update() {
            camera.update();
            if(!modelLoaded) return;

            sendImageToModel();
            if(model.isOutputNew()) {
                readHand();
                Gesture seen = hand.detected ? detectGesture() : Gesture::None;
                if(hand.detected) updatePosition(seen);
                updateGesture(seen);
            }
        }

        void drawCamera() {
            if(!camera.isInitialized()) return;
            float w = 240, h = 180;
            ofPushMatrix();
            ofTranslate(w + 10, ofGetHeight() - h - 10);
            ofScale(-1, 1);
            ofSetColor(255);
            camera.draw(0, 0, w, h);
            if(hand.detected) {
                ofScale(w / IMAGE_SIZE, h / IMAGE_SIZE);
                hand.drawLines();
            }
            ofPopMatrix();
            ofFill();
        }

    private:
        const float IMAGE_SIZE = 224;

        ofVideoGrabber camera;
        ofxTF2::ThreadedModel model;
        cppflow::tensor input;
        bool modelLoaded = false;
        bool newInput = false;

        Gesture lastSeen = Gesture::None;
        int timesSeen = 0;
        float lastMoveTime = -10;

        void sendImageToModel() {
            if(camera.isFrameNew()) {
                ofPixels pixels = camera.getPixels();
                pixels.resize(IMAGE_SIZE, IMAGE_SIZE);
                input = ofxTF2::pixelsToTensor(pixels);
                input = cppflow::cast(input, TF_UINT8, TF_FLOAT);
                input = cppflow::div(input, {255.0f});
                input = cppflow::expand_dims(input, 0);
                newInput = true;
            }
            if(newInput && model.readyForInput()) {
                model.update(input);
                newInput = false;
            }
        }

        void readHand() {
            auto outputs = model.getOutputs();
            std::vector<float> newScore;
            ofxTF2::tensorToVector(outputs[0], hand.positions);
            ofxTF2::tensorToVector(outputs[1], newScore);

            score += (newScore[0] - score) * 0.1;
            if(score > 0.75) hand.detected = true;
            if(score < 0.5) hand.detected = false;
        }

        Gesture detectGesture() {
            bool index = isFingerOpen(8, 6, gesture == Gesture::Move ? 1.0 : 1.1);
            bool middle = isFingerOpen(12, 10, 1.1);
            bool ring = isFingerOpen(16, 14, 1.1);
            bool pinky = isFingerOpen(20, 18, 1.1);
            bool thumbTouchesIndex = distance(4, 8) < 0.35 * distance(0, 9);
            int open = index + middle + ring + pinky;

            if(thumbTouchesIndex && middle && ring) return Gesture::Reproduce;
            if(open == 4) return Gesture::Disperse;
            if(open == 0) return Gesture::Attract;
            if(open == 1 && index) return Gesture::Move;
            return Gesture::None;
        }

        bool isFingerOpen(int tip, int joint, float limit) {
            return distance(0, tip) > limit * distance(0, joint);
        }

        float distance(int a, int b) {
            return glm::distance(getPoint(a), getPoint(b));
        }

        glm::vec2 getPoint(int index) {
            return glm::vec2(hand.getPointAtIndex(index));
        }

        void updatePosition(Gesture seen) {
            if(seen == Gesture::Move || gesture == Gesture::Move) {
                glm::vec2 fingerTip = getPoint(8) / IMAGE_SIZE;
                pos.x = ofMap(fingerTip.x, 0.12, 0.88, Ecosystem::WIDTH, 0, true);
                pos.y = ofMap(fingerTip.y, 0.08, 0.75, 0, Ecosystem::HEIGHT, true);
            }
            else {
                glm::vec2 center = getPoint(9) / IMAGE_SIZE;
                pos.x = (1 - center.x) * Ecosystem::WIDTH;
                pos.y = center.y * Ecosystem::HEIGHT;
            }
        }

        void updateGesture(Gesture seen) {
            timesSeen = seen == lastSeen ? timesSeen + 1 : 1;
            lastSeen = seen;
            int timesNeeded = gesture == Gesture::Move ? 12 : 6;
            if(timesSeen < timesNeeded) return;

            float now = ofGetElapsedTimef();
            if(seen == Gesture::Move) lastMoveTime = now;
            bool justMoved = seen != Gesture::Move && now - lastMoveTime < 2;
            gesture = justMoved ? Gesture::None : seen;
        }
};
