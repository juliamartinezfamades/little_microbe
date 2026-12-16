#pragma once

#include "ofMain.h"

const int SPECIES = 3;

inline int preyOf(int species) {
    return (species + 1) % SPECIES;
}

inline int predatorOf(int species) {
    return (species + 2) % SPECIES;
}

struct Ball {
    glm::vec2 offset = {0, 0};
    float radius = 5;
    float color = 0.5;
    int species = 0;
};

struct Colony {
    int id = 0;
    int species = 0;
    bool alive = true;
    glm::vec2 pos = {0, 0};
    glm::vec2 vel = {0, 0};

    float speed = 40;
    float size = 1;
    float color = 0.5;
    int generation = 1;

    std::vector<Ball> balls;
    std::vector<Ball> food;
    float radius = 5;
    float reach = 5;

    float age = 0;
    float waitToJoin = 0;
    float shownColor = 0.5;
    float flash = 0;
    float seed = 0;

    float mass() const {
        return radius * radius;
    }

    float maxRadius() const {
        return ofClamp(190 * sqrt(size), 120, 230);
    }

    bool isTooBig() const {
        return radius > maxRadius();
    }

    void addMass(float amount) {
        float scale = sqrt(std::max(1.0f, mass() + amount) / mass());
        for(Ball & b : balls) {
            b.radius *= scale;
            b.offset *= scale;
        }
        updateRadius();
    }

    void updateRadius() {
        float total = 0;
        reach = 0;
        for(Ball & b : balls) {
            total += b.radius * b.radius;
            reach = std::max(reach, glm::length(b.offset) + b.radius);
        }
        radius = sqrt(total);
    }

    float distanceTo(glm::vec2 point) const {
        float distance = 100000;
        for(const Ball & b : balls) {
            distance = std::min(distance, glm::distance(point, pos + b.offset) - b.radius);
        }
        return distance;
    }

    float overlapWith(const Colony & other) const {
        if(glm::distance(pos, other.pos) > reach + other.reach) return 0;
        float overlap = 0;
        for(const Ball & a : balls) {
            for(const Ball & b : other.balls) {
                float distance = glm::distance(pos + a.offset, other.pos + b.offset);
                overlap = std::max(overlap, a.radius + b.radius - distance);
            }
        }
        return overlap;
    }
};
