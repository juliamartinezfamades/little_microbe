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
        bool showInfo = true;
        bool saveImage = false;

        ofMesh background;
        ofShader shader;
        ofTrueTypeFont titleFont;
        ofTrueTypeFont textFont;

        float calibrationStart = -1;
        std::ofstream calibrationLog;

        void drawColonies();
        void drawColony(const Colony & c);
        void drawBalls(const std::vector<Ball> & balls, float radius, float reach, glm::vec3 color, float seed);
        void drawGestureRings();
        void drawNewbornRings();
        void drawSelection();

        void drawBanner();
        void drawEvolution();
        void drawSpeciesCard(int species, float x, float y, float w, float h);
        void drawGene(int species, int gene, float x, float y, float w);
        float getGenePosition(int gene, float value);
        std::string describeChange(int gene, float value);
        void drawHelp();

        void updateCalibration();
        void drawCalibration();

        void drawBox(float x, float y, float w, float h);
        void drawText(const ofTrueTypeFont & font, const std::string & text, float x, float y, float align = 0);
};
