#pragma once

#include "ofMain.h"

class Hand {

    public:

        Hand() = default;
        virtual ~Hand() {}

        std::vector<float> positions;
        float palm = 0;
        float landmark = 0;
        bool detected = false;

        static const struct Fingers {
            std::size_t size = 5;
            std::size_t  thumb[5] = {0,  1,  2,  3,  4};
            std::size_t  index[5] = {0,  5,  6,  7,  8};
            std::size_t middle[5] = {0,  9, 10, 11, 12};
            std::size_t   ring[5] = {0, 13, 14, 15, 16};
            std::size_t  pinky[5] = {0, 17, 18, 19, 20};
        } fingers;

        void draw();

        void drawLines();

        void drawPoints();

        glm::vec3 getPointAtIndex(std::size_t index);
};
