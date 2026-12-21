#pragma once

#include "ofMain.h"

class Hand {

    public:
        std::vector<float> positions;
        bool detected = false;

        glm::vec3 getPoint(int index);
        void drawLines();
};
