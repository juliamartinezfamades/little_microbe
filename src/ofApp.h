#pragma once

#include "ofMain.h"
#include "Ecosystem.h"
#include "HandControl.h"
#include "Sound.h"

class ofApp : public ofBaseApp {

    public:
        void setup();
        void update();
        void draw();
        void exit();

        void keyPressed(int key);
        void keyReleased(int key);
        void mousePressed(int x, int y, int button);
        void mouseReleased(int x, int y, int button);

        Ecosystem ecosystem;
        HandControl handControl;
        Sound sound;

        Gesture gesture = Gesture::None;
        Gesture keyGesture = Gesture::None;
        glm::vec2 handPos = {0, 0};
        void updateGesture();

        bool showInfo = true;
        bool saveImage = false;

        ofMesh background;
        ofShader shader;
        ofTrueTypeFont titleFont;
        ofTrueTypeFont textFont;
        void setupBackground();

        void drawColonies();
        void drawColony(const Colony & c);
        void drawBalls(const std::vector<Ball> & balls, float radius, float reach, glm::vec3 color, float seed);

        void drawGestureRings();
        void drawNewbornRings();
        void drawSelection();

        void drawBanner();
        void drawEvolution();
        void drawGene(float x, float y, float w, int species, int gene);
        float getGenePosition(const Colony & c, int gene);
        void drawBox(float x, float y, float w, float h);
        void drawCentered(const ofTrueTypeFont & font, const std::string & text, float x, float y);
};
