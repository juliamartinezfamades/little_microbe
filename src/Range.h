#pragma once

#include "ofMath.h"

typedef struct Range {
    float inmin = 0;
    float inmax = 1;
    float outmin = 0;
    float outmax = 1;

    float map(float v) const {
        float min = outmin;
        float max = outmax;
        if(min > max) {
            min = outmax;
            max = outmin;
        }
        return ofClamp(ofMap(v, inmin, inmax, outmin, outmax), min, max);
    }
} Range;
