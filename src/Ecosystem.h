#pragma once

#include "ofMain.h"

enum class Gesture { None, Reproduce, Attract, Disperse };

struct Ball {
    glm::vec2 offset = {0, 0};
    float radius = 5;
    float color = 0;
};

struct Colony {
    int species = 0;
    glm::vec2 pos = {0, 0};
    glm::vec2 vel = {0, 0};

    float speed = 40;
    float size = 1;
    float color = 0;

    std::vector<Ball> balls;
    std::vector<Ball> food;

    float radius = 5;
    float reach = 5;
    float rest = 0;
    float seed = 0;
    bool alive = true;
};

class Ecosystem {

    public:
        static const int SPECIES = 3;
        static const int WIDTH = 1280;
        static const int HEIGHT = 720;
        static const int START = 22;
        static const int MIN = 9;
        static const int MAX = 40;
        static const int MAX_BALLS = 12;
        static const int MAX_RADIUS = 190;

        std::vector<Colony> colonies;

        int count[SPECIES] = {0, 0, 0};
        float cover[SPECIES] = {0, 0, 0};
        float avgSpeed[SPECIES] = {0, 0, 0};
        float avgSize[SPECIES] = {0, 0, 0};
        int dominant = 0;

        void setup() {
            colonies.clear();
            for(int s = 0; s < SPECIES; ++s) {
                for(int i = 0; i < START; ++i) {
                    colonies.push_back(newColony(s));
                }
            }
            measure();
        }

        void update(float dt, Gesture gesture, glm::vec2 hand) {
            std::vector<Colony> babies;

            for(Colony & c : colonies) {
                move(c, dt, gesture, hand);
                grow(c, dt, gesture);
                digest(c, dt);
                smooth(c, dt);
                reproduce(c, dt, gesture, babies);
                if(gesture == Gesture::Disperse) split(c, dt, babies);
            }

            for(std::size_t i = 0; i < colonies.size(); ++i) {
                for(std::size_t j = i + 1; j < colonies.size(); ++j) {
                    touch(colonies[i], colonies[j], dt);
                }
            }

            ofRemove(colonies, [](Colony & c) { return !c.alive; });
            for(Colony & b : babies) colonies.push_back(b);
            measure();
            for(int s = 0; s < SPECIES; ++s) {
                while(count[s] < MIN) {
                    colonies.push_back(rescue(s));
                    count[s]++;
                }
            }
            measure();
        }

    private:
        const float baseColor[SPECIES] = {0.05, 0.5, 0.95};

        void move(Colony & c, float dt, Gesture gesture, glm::vec2 hand) {
            float angle = ofRandom(TWO_PI);
            glm::vec2 dir = glm::vec2(cos(angle), sin(angle)) * 1.5f;

            Colony * prey = closest(c, (c.species + 1) % SPECIES, 220);
            Colony * predator = closest(c, (c.species + 2) % SPECIES, 70);
            Colony * friendly = closest(c, c.species, 160);
            if(prey) dir += direction(c.pos, prey->pos);
            if(predator) dir -= direction(c.pos, predator->pos) * 0.8f;
            if(friendly && c.rest <= 0) dir += direction(c.pos, friendly->pos) * 0.8f;

            float power = 1;
            if(gesture == Gesture::Attract || gesture == Gesture::Disperse) {
                float way = gesture == Gesture::Attract ? 1 : -1;
                dir += direction(c.pos, hand) * way * 4.0f;
                power = 4;
            }

            float maxSpeed = c.speed * power / (1 + c.radius / 40);
            glm::vec2 wanted = direction(glm::vec2(0, 0), dir) * maxSpeed;
            c.vel += (wanted - c.vel) * std::min(1.0f, 2 * dt);
            c.pos += c.vel * dt;

            float margin = c.radius * 0.6;
            c.pos.x = ofClamp(c.pos.x, margin, WIDTH - margin);
            c.pos.y = ofClamp(c.pos.y, margin, HEIGHT - margin);
            c.rest -= dt;
        }

        void grow(Colony & c, float dt, Gesture gesture) {
            if(c.radius > MAX_RADIUS) {
                addMass(c, -mass(c) * 0.02f * dt);
                return;
            }
            float room = std::max(0.0f, 1 - (cover[0] + cover[1] + cover[2]) / 0.55f);
            float rate = 0.07 * c.size * room;
            if(gesture == Gesture::Reproduce) rate *= 2;
            addMass(c, mass(c) * rate * dt);
        }

        void reproduce(Colony & c, float dt, Gesture gesture, std::vector<Colony> & babies) {
            float chance = c.radius > 14 ? 0.08 : 0;
            if(c.radius > MAX_RADIUS) chance *= 4;
            if(gesture == Gesture::Reproduce) chance = 0.5;
            if(count[c.species] >= MAX || ofRandom(1) > chance * dt) return;
            count[c.species]++;
            babies.push_back(child(c));
        }

        void touch(Colony & a, Colony & b, float dt) {
            if(!a.alive || !b.alive) return;
            float overlap = getOverlap(a, b);
            if(overlap <= 0) return;

            if(a.species == b.species) {
                Colony & big = a.radius > b.radius ? a : b;
                Colony & small = a.radius > b.radius ? b : a;
                if(a.rest <= 0 && b.rest <= 0 && overlap > small.radius * 0.2) join(big, small);
                return;
            }

            bool aEats = b.species == (a.species + 1) % SPECIES;
            Colony & hunter = aEats ? a : b;
            Colony & prey = aEats ? b : a;
            if(prey.radius < hunter.radius * 0.7) {
                if(overlap > prey.radius * 1.3) swallow(hunter, prey);
                return;
            }
            float bite = std::min(hunter.radius * 4 * dt, mass(prey) * 0.5f);
            addMass(prey, -bite);
            addMass(hunter, hunter.radius > MAX_RADIUS ? bite * 0.3f : bite);
            hunter.color = mixColor(hunter, prey.color, bite / mass(hunter) * 0.3);
            if(prey.radius < 3) prey.alive = false;
        }

        void join(Colony & big, Colony & small) {
            float part = mass(small) / (mass(big) + mass(small));
            for(Ball & b : small.balls) {
                b.offset += small.pos - big.pos;
                big.balls.push_back(b);
            }
            for(Ball & f : small.food) {
                f.offset += small.pos - big.pos;
                big.food.push_back(f);
            }
            big.speed = ofLerp(big.speed, small.speed, part);
            big.size = ofLerp(big.size, small.size, part);
            big.color = ofLerp(big.color, small.color, part);
            big.color = mixColor(big, big.color + ofRandom(-0.06, 0.06), 1);
            small.alive = false;

            while(big.balls.size() > MAX_BALLS) {
                int smallest = 1;
                for(std::size_t i = 2; i < big.balls.size(); ++i) {
                    if(big.balls[i].radius < big.balls[smallest].radius) smallest = i;
                }
                float r = big.balls[smallest].radius;
                big.balls[0].radius = sqrt(big.balls[0].radius * big.balls[0].radius + r * r);
                big.balls.erase(big.balls.begin() + smallest);
            }
            updateRadius(big);
        }

        void swallow(Colony & hunter, Colony & prey) {
            Ball f;
            f.offset = prey.pos - hunter.pos;
            f.radius = prey.radius;
            f.color = prey.color;
            hunter.food.push_back(f);
            prey.alive = false;
        }

        void digest(Colony & c, float dt) {
            for(Ball & f : c.food) {
                float eaten = std::min(f.radius * f.radius, (f.radius * f.radius * 0.06f + 2) * dt);
                f.radius = sqrt(f.radius * f.radius - eaten);
                f.offset *= 1 - 0.03f * dt;
                addMass(c, eaten);
                c.color = mixColor(c, f.color, eaten / mass(c) * 0.5);
            }
            ofRemove(c.food, [](Ball & f) { return f.radius < 2; });
        }

        void smooth(Colony & c, float dt) {
            for(std::size_t i = 1; i < c.balls.size(); ++i) {
                float r2 = c.balls[i].radius * c.balls[i].radius;
                float moved = std::min(r2, (r2 * 0.05f + 0.5f) * dt);
                c.balls[i].radius = sqrt(r2 - moved);
                c.balls[0].radius = sqrt(c.balls[0].radius * c.balls[0].radius + moved);
            }
            for(std::size_t i = c.balls.size() - 1; i > 0; --i) {
                if(c.balls[i].radius < 1.5) c.balls.erase(c.balls.begin() + i);
            }
            updateRadius(c);
        }

        void split(Colony & c, float dt, std::vector<Colony> & babies) {
            if(c.balls.size() < 2 || count[c.species] >= MAX || ofRandom(1) > 1.5 * dt) return;
            Colony part = child(c);
            Ball last = c.balls.back();
            c.balls.pop_back();
            part.pos = c.pos + last.offset;
            part.balls[0].radius = last.radius;
            updateRadius(part);
            updateRadius(c);
            count[c.species]++;
            babies.push_back(part);
        }

        Colony newColony(int species) {
            Colony c;
            c.species = species;
            c.pos = glm::vec2(ofRandom(WIDTH), ofRandom(HEIGHT));
            c.speed = ofRandom(35, 45);
            c.size = ofRandom(0.9, 1.1);
            c.color = baseColor[species] + ofRandom(-0.05, 0.05);
            c.seed = ofRandom(1000);
            c.balls.push_back(Ball());
            c.balls[0].radius = ofRandom(6, 16);
            updateRadius(c);
            return c;
        }

        Colony child(const Colony & parent) {
            Colony c = newColony(parent.species);
            float angle = ofRandom(TWO_PI);
            glm::vec2 dir(cos(angle), sin(angle));
            c.pos = parent.pos + dir * (parent.reach + 8);
            c.vel = dir * 60.0f;
            c.speed = ofClamp(parent.speed * ofRandom(0.85, 1.15), 15, 90);
            c.size = ofClamp(parent.size * ofRandom(0.85, 1.15), 0.5, 2);
            c.color = mixColor(c, parent.color + ofRandom(-0.05, 0.05), 1);
            c.balls[0].radius = ofRandom(4, 9);
            c.rest = 6;
            updateRadius(c);
            return c;
        }

        Colony rescue(int species) {
            for(int tries = 0; tries < 50; ++tries) {
                const Colony & c = colonies[(int)ofRandom(colonies.size() - 0.01)];
                if(c.species != species) continue;
                Colony baby = child(c);
                baby.pos = glm::vec2(ofRandom(WIDTH), ofRandom(HEIGHT));
                return baby;
            }
            return newColony(species);
        }

        float mixColor(const Colony & c, float other, float amount) {
            float base = baseColor[c.species];
            return ofClamp(ofLerp(c.color, other, amount), base - 0.13f, base + 0.13f);
        }

        float mass(const Colony & c) {
            return c.radius * c.radius;
        }

        void addMass(Colony & c, float amount) {
            float before = mass(c);
            float scale = sqrt(std::max(1.0f, before + amount) / before);
            for(Ball & b : c.balls) {
                b.radius *= scale;
                b.offset *= scale;
            }
            updateRadius(c);
        }

        void updateRadius(Colony & c) {
            float total = 0;
            c.reach = 0;
            for(Ball & b : c.balls) {
                total += b.radius * b.radius;
                c.reach = std::max(c.reach, glm::length(b.offset) + b.radius);
            }
            c.radius = sqrt(total);
        }

        float getOverlap(const Colony & a, const Colony & b) {
            if(glm::distance(a.pos, b.pos) > a.reach + b.reach) return 0;
            float best = 0;
            for(const Ball & x : a.balls) {
                for(const Ball & y : b.balls) {
                    float d = glm::distance(a.pos + x.offset, b.pos + y.offset);
                    best = std::max(best, x.radius + y.radius - d);
                }
            }
            return best;
        }

        Colony * closest(const Colony & c, int species, float maxDistance) {
            Colony * best = nullptr;
            float bestDistance = maxDistance;
            for(Colony & other : colonies) {
                if(other.species != species || &other == &c) continue;
                float d = glm::distance(c.pos, other.pos) - c.radius - other.radius;
                if(d < bestDistance) {
                    bestDistance = d;
                    best = &other;
                }
            }
            return best;
        }

        glm::vec2 direction(glm::vec2 a, glm::vec2 b) {
            float d = glm::distance(a, b);
            if(d < 0.001) return glm::vec2(0, 0);
            return (b - a) / d;
        }

        void measure() {
            for(int s = 0; s < SPECIES; ++s) {
                count[s] = 0;
                cover[s] = 0;
                avgSpeed[s] = 0;
                avgSize[s] = 0;
            }
            for(Colony & c : colonies) {
                count[c.species]++;
                cover[c.species] += mass(c) * PI / (WIDTH * HEIGHT);
                avgSpeed[c.species] += c.speed;
                avgSize[c.species] += c.size;
            }
            dominant = 0;
            for(int s = 0; s < SPECIES; ++s) {
                if(cover[s] > cover[dominant]) dominant = s;
                if(count[s] == 0) continue;
                avgSpeed[s] /= count[s];
                avgSize[s] /= count[s];
            }
        }
};
