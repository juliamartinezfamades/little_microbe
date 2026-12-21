// Webcam -> hand landmark model (21 points) -> gesture and position.
// Model loading and image preprocessing follow the ZKM HandTracker example.
// Gesture recognition was the hardest part, especially the two-finger pose.
#pragma once

#include "ofMain.h"
#include "ofxTensorFlow2.h"
#include "Ecosystem.h"

// The 21 landmarks: 0 is the wrist, 4, 8, 12, 16 and 20 are the fingertips.
struct Hand {
    std::vector<float> positions;
    bool detected = false;

    glm::vec3 getPoint(int index) const {
        return glm::vec3(positions[index * 3], positions[index * 3 + 1], positions[index * 3 + 2]);
    }

    void drawLines() const {
        ofNoFill();
        ofSetColor(255);
        ofSetLineWidth(5);
        for(int finger = 0; finger < 5; ++finger) {
            ofBeginShape();
            ofVertex(getPoint(0));
            for(int joint = 1; joint <= 4; ++joint) ofVertex(getPoint(finger * 4 + joint));
            ofEndShape();
        }
        ofSetLineWidth(1);
    }
};

class HandControl {

    public:
        Gesture gesture = Gesture::None;
        glm::vec2 pos = {0, 0};
        float score = 0;
        std::string openFingers;
        bool newHand = false;
        float rawScore = 0;
        Hand hand;

        // The model runs in its own thread so the animation stays fluid.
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
            newHand = false;
            if(!modelLoaded) return;

            sendImageToModel();
            if(model.isOutputNew()) {
                readHand();
                newHand = true;
                Gesture seen = hand.detected ? detectGesture() : Gesture::None;
                if(hand.detected) updatePosition(seen);
                updateGesture(seen);
            }
        }

        void drawCamera() {
            if(!camera.isInitialized()) return;
            float size = 180;
            float side = std::min(camera.getWidth(), camera.getHeight());
            ofPushMatrix();
            ofTranslate(size + 10, ofGetHeight() - size - 10);
            ofScale(-1, 1);
            ofSetColor(255);
            camera.getTexture().drawSubsection(0, 0, size, size, (camera.getWidth() - side) / 2, (camera.getHeight() - side) / 2, side, side);
            if(hand.detected) {
                ofScale(size / IMAGE_SIZE, size / IMAGE_SIZE);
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

        float votes[5] = {};
        float lastMoveTime = -10;

        // Square crop, resize to 224x224 and normalise to 0..1.
        void sendImageToModel() {
            if(camera.isFrameNew()) {
                ofPixels pixels = camera.getPixels();
                int side = std::min(pixels.getWidth(), pixels.getHeight());
                pixels.crop((pixels.getWidth() - side) / 2, (pixels.getHeight() - side) / 2, side, side);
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

        // Smoothed confidence with two thresholds (on > 0.75, off < 0.5) to avoid flicker.
        void readHand() {
            auto outputs = model.getOutputs();
            std::vector<float> newScore;
            ofxTF2::tensorToVector(outputs[0], hand.positions);
            ofxTF2::tensorToVector(outputs[1], newScore);

            rawScore = newScore[0];
            score += (newScore[0] - score) * 0.1;
            if(score > 0.75) hand.detected = true;
            if(score < 0.5) hand.detected = false;
        }

        // A finger is open if its tip is farther from the wrist than its middle joint.
        Gesture detectGesture() {
            // Thresholds are looser for the current gesture, so it is not lost easily.
            bool moving = gesture == Gesture::Move;
            bool index = isFingerOpen(8, 6, moving ? 0.95 : 1.05);
            bool middle = isFingerOpen(12, 10, moving ? 1.25 : gesture == Gesture::Reproduce ? 1.0 : 1.1);
            bool ring = isFingerOpen(16, 14);
            bool pinky = isFingerOpen(20, 18);
            bool thumb = distance(4, 9) > (moving ? 0.6 : 0.75) * distance(0, 9);
            int open = index + middle + ring + pinky;

            const bool isOpen[] = {thumb, index, middle, ring, pinky};
            const std::string names[] = {"thumb ", "index ", "middle ", "ring ", "pinky "};
            openFingers = "";
            for(int i = 0; i < 5; ++i) if(isOpen[i]) openFingers += names[i];

            if(open == 4) return Gesture::Disperse;
            if(index && middle && !ring && !pinky) return Gesture::Reproduce;
            if(thumb && index && !middle && !(ring && pinky)) return Gesture::Move;
            if(open == 0) return Gesture::Attract;
            return Gesture::None;
        }

        bool isFingerOpen(int tip, int joint, float limit = 1.1) {
            return distance(0, tip) > limit * distance(0, joint);
        }

        float distance(int a, int b) {
            return glm::distance(glm::vec2(hand.getPoint(a)), glm::vec2(hand.getPoint(b)));
        }

        // Mirrored position: index tip to move, palm point for the other gestures.
        void updatePosition(Gesture seen) {
            if(seen == Gesture::Move || gesture == Gesture::Move) {
                glm::vec3 fingerTip = hand.getPoint(8) / IMAGE_SIZE;
                pos.x = ofMap(fingerTip.x, 0.12, 0.88, Ecosystem::WIDTH, 0, true);
                pos.y = ofMap(fingerTip.y, 0.08, 0.75, 0, Ecosystem::HEIGHT, true);
            }
            else {
                glm::vec3 center = hand.getPoint(9) / IMAGE_SIZE;
                pos.x = (1 - center.x) * Ecosystem::WIDTH;
                pos.y = center.y * Ecosystem::HEIGHT;
            }
        }

        // Weighted voting over recent frames; 2 s lock after moving a colony.
        void updateGesture(Gesture seen) {
            for(float & v : votes) v *= 0.8;
            votes[(int)seen] += 1;
            int best = 0;
            for(int g = 1; g < 5; ++g) if(votes[g] > votes[best]) best = g;
            float needed = gesture == Gesture::Move ? 3.5 : 2.5;
            if(votes[best] < needed) return;

            Gesture winner = (Gesture)best;
            float now = ofGetElapsedTimef();
            if(winner == Gesture::Move) lastMoveTime = now;
            bool justMoved = winner != Gesture::Move && now - lastMoveTime < 2;
            gesture = justMoved ? Gesture::None : winner;
        }
};
