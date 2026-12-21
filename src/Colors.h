// Names and colour ramps of the three species.
#pragma once

#include "ofMain.h"
#include "Colony.h"

const std::string speciesNames[SPECIES] = {"yellow", "green", "pink"};

const glm::vec3 lightColors[SPECIES] = {{1.00, 0.96, 0.70}, {0.84, 0.94, 0.66}, {1.00, 0.83, 0.85}};
const glm::vec3 middleColors[SPECIES] = {{0.98, 0.80, 0.22}, {0.47, 0.74, 0.36}, {0.94, 0.46, 0.60}};
const glm::vec3 darkColors[SPECIES] = {{0.80, 0.47, 0.04}, {0.08, 0.37, 0.28}, {0.60, 0.08, 0.32}};

// Interpolates light -> middle -> dark according to the colour gene.
inline glm::vec3 getColor(int species, float tone) {
    if(tone < 0.5) return glm::mix(lightColors[species], middleColors[species], tone * 2);
    return glm::mix(middleColors[species], darkColors[species], tone * 2 - 1);
}

inline ofColor getOfColor(int species, float tone, float alpha = 255) {
    glm::vec3 color = getColor(species, tone) * 255.0f;
    return ofColor(color.r, color.g, color.b, alpha);
}
