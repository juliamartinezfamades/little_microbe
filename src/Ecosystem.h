// Rules of the artificial life simulation.
// Algorithms: autonomous steering behaviours (wander, seek, flee, cohesion) and
// evolution by inheritance and mutation. There is no explicit fitness function:
// the genes that spread are those of the colonies that survive and reproduce.
#pragma once

#include "ofMain.h"
#include "Colony.h"

enum class Gesture { None, Reproduce, Attract, Disperse, Move };

// Per-species averages, used by the interface and the sound.
struct Stats {
    int count = 0;
    float cover = 0;
    float avgSpeed = 0;
    float avgSize = 0;
    float avgColor = 0;
    float avgGeneration = 0;

    float gene(int g) const {
        return g == 0 ? avgColor : g == 1 ? avgSpeed : avgSize;
    }
};

class Ecosystem {

    public:
        static const int WIDTH = 1280;
        static const int HEIGHT = 720;

        std::vector<Colony> colonies;
        Stats stats[SPECIES];
        int births[SPECIES] = {};
        int meals[SPECIES] = {};
        int dominant = 0;

        const float SELECT_TIME = 0.4;
        int touchedId = -1;
        int heldId = -1;
        float touchTime = 0;

        // Restarts the dish with the same number of colonies per species.
        void setup() {
            colonies.clear();
            for(int s = 0; s < SPECIES; ++s) {
                for(int i = 0; i < START_COUNT; ++i) {
                    colonies.push_back(newColony(s));
                    colonies.back().age = 10;
                }
            }
            measure();
        }

        // One simulation step: individual behaviour, then encounters between pairs.
        void update(float newDt, Gesture newGesture, glm::vec2 newHand) {
            dt = newDt;
            gesture = newGesture;
            hand = newHand;
            babies.clear();
            for(int s = 0; s < SPECIES; ++s) births[s] = meals[s] = 0;

            selectWithFinger();
            for(Colony & c : colonies) {
                move(c);
                grow(c);
                digest(c);
                melt(c);
                reproduce(c);
                if(gesture == Gesture::Disperse) split(c);
            }
            for(std::size_t i = 0; i < colonies.size(); ++i) {
                for(std::size_t j = i + 1; j < colonies.size(); ++j) {
                    meet(colonies[i], colonies[j]);
                }
            }

            // Deaths and births are applied after the loops, so the list is not changed while used.
            ofRemove(colonies, [](Colony & c) { return !c.alive; });
            for(Colony & b : babies) colonies.push_back(b);
            measure();
            rescueSmallSpecies();
            measure();
        }

        Colony * find(int id) {
            for(Colony & c : colonies) {
                if(c.id == id) return &c;
            }
            return nullptr;
        }

    private:
        // Population limits: no species goes extinct or floods the dish.
        static const int START_COUNT = 22;
        static const int MIN_COUNT = 9;
        static const int MAX_COUNT = 40;
        static const int MAX_BALLS = 12;

        float dt = 0;
        Gesture gesture = Gesture::None;
        glm::vec2 hand = {0, 0};
        glm::vec2 grabOffset = {0, 0};
        std::vector<Colony> babies;
        int nextId = 0;

        // A colony is grabbed after the fingertip stays on it for SELECT_TIME.
        void selectWithFinger() {
            if(gesture != Gesture::Move) {
                touchedId = -1;
                heldId = -1;
                touchTime = 0;
                return;
            }
            if(find(heldId)) return;

            Colony * touched = colonyUnderHand();
            int id = touched ? touched->id : -1;
            touchTime = id == touchedId ? touchTime + dt : 0;
            touchedId = id;

            heldId = -1;
            if(touched && touchTime > SELECT_TIME) {
                heldId = id;
                grabOffset = touched->pos - hand;
            }
        }

        Colony * colonyUnderHand() {
            Colony * best = nullptr;
            float bestDistance = 30;
            for(Colony & c : colonies) {
                float distance = c.distanceTo(hand);
                if(distance < 0) distance = c.radius - 1000;
                if(distance < bestDistance) {
                    bestDistance = distance;
                    best = &c;
                }
            }
            return best;
        }

        // Smooth steering towards the wanted velocity; the held colony follows the hand.
        void move(Colony & c) {
            c.vel += (wantedVelocity(c) - c.vel) * std::min(1.0f, 2 * dt);
            if(c.id == heldId) c.vel = (hand + grabOffset - c.pos) * 8.0f;
            c.pos += c.vel * dt;

            float margin = c.radius * 0.6;
            c.pos.x = ofClamp(c.pos.x, margin, WIDTH - margin);
            c.pos.y = ofClamp(c.pos.y, margin, HEIGHT - margin);

            c.age += dt;
            c.waitToJoin -= dt;
            c.flash -= dt;
            c.shownColor += (c.color - c.shownColor) * std::min(1.0f, dt);
        }

        // Weighted sum of behaviours; bigger colonies are slower.
        glm::vec2 wantedVelocity(const Colony & c) {
            glm::vec2 dir = randomDirection() * 1.5f;
            dir += toClosest(c, 220, [&](const Colony & o) { return c.canEat(o); });
            dir -= toClosest(c, 70, [&](const Colony & o) { return o.canEat(c); }) * 0.8f;
            if(c.waitToJoin <= 0) dir += toClosest(c, 160, [&](const Colony & o) { return o.species == c.species; }) * 0.8f;
            if(gesture == Gesture::Attract) dir += direction(c.pos, hand) * 4.0f;
            if(gesture == Gesture::Disperse) dir -= direction(c.pos, hand) * 4.0f;

            bool handPushes = gesture == Gesture::Attract || gesture == Gesture::Disperse;
            float maxSpeed = c.speed * (handPushes ? 4 : 1) / (1 + c.radius / 40);
            return direction(glm::vec2(0, 0), dir) * maxSpeed;
        }

        // Growth depends on the size gene and on the free space in the dish.
        void grow(Colony & c) {
            if(c.isTooBig()) {
                c.addMass(-c.mass() * 0.02f * dt);
                return;
            }
            float totalCover = stats[0].cover + stats[1].cover + stats[2].cover;
            float room = std::max(0.0f, 1 - totalCover / 0.55f);
            float rate = 0.07 * c.size * room;
            if(gesture == Gesture::Reproduce) rate *= 2;
            c.addMass(c.mass() * rate * dt);
        }

        // Swallowed prey slowly turns into mass of the hunter.
        void digest(Colony & c) {
            for(Ball & f : c.food) {
                float foodMass = f.radius * f.radius;
                float eaten = std::min(foodMass, (foodMass * 0.06f + 2) * dt);
                f.radius = sqrt(foodMass - eaten);
                f.offset *= 1 - 0.03f * dt;
                c.addMass(eaten);
            }
            ofRemove(c.food, [](Ball & f) { return f.radius < 2; });
        }

        // Secondary blobs are gradually absorbed by the main one after a merge.
        void melt(Colony & c) {
            Ball & main = c.balls[0];
            for(std::size_t i = 1; i < c.balls.size(); ++i) {
                Ball & b = c.balls[i];
                float ballMass = b.radius * b.radius;
                float moved = std::min(ballMass, (ballMass * 0.05f + 0.5f) * dt);
                b.radius = sqrt(ballMass - moved);
                if(glm::length(b.offset) > main.radius) b.offset *= 1 - 0.4f * dt;
                main.radius = sqrt(main.radius * main.radius + moved);
            }
            for(std::size_t i = c.balls.size() - 1; i > 0; --i) {
                if(c.balls[i].radius < 1.5) c.balls.erase(c.balls.begin() + i);
            }
            c.updateRadius();
        }

        // Random births; more likely for big colonies and with the V gesture.
        void reproduce(Colony & c) {
            float chance = c.radius > 14 ? 0.08 : 0;
            if(c.isTooBig()) chance *= 4;
            if(gesture == Gesture::Reproduce) chance = 0.5;
            if(stats[c.species].count >= MAX_COUNT || ofRandom(1) > chance * dt) return;

            stats[c.species].count++;
            babies.push_back(newChild(c));
            births[c.species]++;
        }

        // Open hand: a blob breaks off and becomes a new colony.
        void split(Colony & c) {
            if(c.balls.size() < 2 || stats[c.species].count >= MAX_COUNT || ofRandom(1) > 1.5 * dt) return;

            Colony part = newChild(c);
            part.pos = c.pos + c.balls.back().offset;
            part.balls[0].radius = c.balls.back().radius;
            part.updateRadius();
            c.balls.pop_back();
            c.updateRadius();

            stats[c.species].count++;
            babies.push_back(part);
            births[c.species]++;
        }

        // Same species merge, different species fight.
        void meet(Colony & a, Colony & b) {
            if(!a.alive || !b.alive) return;
            float overlap = a.overlapWith(b);
            if(overlap <= 0) return;

            if(a.species == b.species) {
                if(a.radius > b.radius) meetFriend(a, b, overlap);
                else meetFriend(b, a, overlap);
            }
            else if(a.radius >= b.radius) hunt(a, b, overlap);
            else hunt(b, a, overlap);
        }

        void meetFriend(Colony & big, Colony & small, float overlap) {
            bool ready = big.waitToJoin <= 0 && small.waitToJoin <= 0 && overlap > small.radius * 0.2;
            bool isHeld = big.id == heldId || small.id == heldId;
            bool joinedByHand = isHeld && big.age > 1.5 && small.age > 1.5;
            if(!ready && !joinedByHand) return;

            if(isHeld) {
                heldId = big.id;
                grabOffset = big.pos - hand;
                big.flash = 1;
            }
            join(big, small);
        }

        // Merging mixes the genes, weighted by mass, plus a small colour mutation.
        void join(Colony & big, Colony & small) {
            float part = small.mass() / (big.mass() + small.mass());
            big.speed = ofLerp(big.speed, small.speed, part);
            big.size = ofLerp(big.size, small.size, part);
            big.color = ofClamp(ofLerp(big.color, small.color, part * 0.5f) + ofRandom(-0.12, 0.12), 0, 1);
            big.generation = std::max(big.generation, small.generation);

            for(Ball b : small.balls) {
                b.offset += small.pos - big.pos;
                big.balls.push_back(b);
            }
            for(Ball f : small.food) {
                f.offset += small.pos - big.pos;
                big.food.push_back(f);
            }
            while(big.balls.size() > MAX_BALLS) removeSmallestBall(big);
            big.updateRadius();
            small.alive = false;
        }

        void removeSmallestBall(Colony & c) {
            int smallest = 1;
            for(std::size_t i = 2; i < c.balls.size(); ++i) {
                if(c.balls[i].radius < c.balls[smallest].radius) smallest = i;
            }
            Ball & main = c.balls[0];
            float r = c.balls[smallest].radius;
            main.radius = sqrt(main.radius * main.radius + r * r);
            c.balls.erase(c.balls.begin() + smallest);
        }

        // Much smaller prey is swallowed whole, similar sizes are bitten. A held colony is safe.
        void hunt(Colony & hunter, Colony & prey, float overlap) {
            if(prey.id == heldId) return;
            if(prey.radius < hunter.radius * 0.7) {
                if(overlap > prey.radius * 1.3) swallow(hunter, prey);
            }
            else bite(hunter, prey);
        }

        void swallow(Colony & hunter, Colony & prey) {
            hunter.food.push_back({prey.pos - hunter.pos, prey.radius, prey.color, prey.species});
            meals[hunter.species]++;
            hunter.color = ofClamp(hunter.color + ofRandom(-0.05, 0.05), 0, 1);
            prey.alive = false;
        }

        void bite(Colony & hunter, Colony & prey) {
            float amount = std::min(hunter.radius * 4 * dt, prey.mass() * 0.5f);
            prey.addMass(-amount);
            hunter.addMass(hunter.isTooBig() ? amount * 0.3f : amount);
            if(prey.radius < 3) prey.alive = false;
        }

        Colony newColony(int species) {
            Colony c;
            c.id = nextId++;
            c.species = species;
            c.pos = glm::vec2(ofRandom(WIDTH), ofRandom(HEIGHT));
            c.speed = ofRandom(35, 45);
            c.size = ofRandom(0.9, 1.1);
            c.color = ofRandom(0.46, 0.54);
            c.shownColor = c.color;
            c.seed = ofRandom(1000);
            c.balls.push_back(Ball());
            c.balls[0].radius = ofRandom(6, 16);
            c.updateRadius();
            return c;
        }

        // Inheritance: parent genes multiplied or shifted by a random mutation.
        Colony newChild(const Colony & parent) {
            Colony c = newColony(parent.species);
            glm::vec2 dir = randomDirection();
            c.pos = parent.pos + dir * (parent.reach + 8);
            c.vel = dir * 60.0f;
            c.speed = ofClamp(parent.speed * ofRandom(0.75, 1.3), 15, 120);
            c.size = ofClamp(parent.size * ofRandom(0.75, 1.3), 0.4, 2.5);
            c.color = ofClamp(parent.color + ofRandom(-0.18, 0.18), 0, 1);
            c.shownColor = c.color;
            c.generation = parent.generation + 1;
            c.waitToJoin = 6;
            c.balls[0].radius = ofRandom(5, 9) * sqrt(c.size);
            c.updateRadius();
            return c;
        }

        void rescueSmallSpecies() {
            for(int s = 0; s < SPECIES; ++s) {
                while(stats[s].count < MIN_COUNT) {
                    colonies.push_back(newSurvivor(s));
                    stats[s].count++;
                }
            }
        }

        // Refills a nearly extinct species, from an existing parent when possible.
        Colony newSurvivor(int species) {
            const Colony * parent = nullptr;
            for(const Colony & c : colonies) {
                if(c.species != species || ofRandom(1) < 0.5) continue;
                if(!parent || c.radius > parent->radius) parent = &c;
            }
            if(!parent) return newColony(species);

            Colony baby = newChild(*parent);
            baby.pos = glm::vec2(ofRandom(WIDTH), ofRandom(HEIGHT));
            return baby;
        }

        // Direction to the closest colony that fulfils a condition.
        template<class Wanted>
        glm::vec2 toClosest(const Colony & c, float maxDistance, Wanted wanted) {
            glm::vec2 closest = c.pos;
            for(const Colony & other : colonies) {
                if(other.id == c.id || !wanted(other)) continue;
                float distance = glm::distance(c.pos, other.pos) - c.radius - other.radius;
                if(distance < maxDistance) {
                    maxDistance = distance;
                    closest = other.pos;
                }
            }
            return direction(c.pos, closest);
        }

        glm::vec2 direction(glm::vec2 from, glm::vec2 to) {
            float distance = glm::distance(from, to);
            if(distance < 0.001) return glm::vec2(0, 0);
            return (to - from) / distance;
        }

        glm::vec2 randomDirection() {
            float angle = ofRandom(TWO_PI);
            return glm::vec2(cos(angle), sin(angle));
        }

        // Recomputes the statistics and the dominant species (most area).
        void measure() {
            for(Stats & s : stats) s = Stats();
            for(Colony & c : colonies) {
                Stats & s = stats[c.species];
                s.count++;
                s.cover += c.mass() * PI / (WIDTH * HEIGHT);
                s.avgSpeed += c.speed;
                s.avgSize += c.size;
                s.avgColor += c.color;
                s.avgGeneration += c.generation;
            }
            dominant = 0;
            for(int i = 0; i < SPECIES; ++i) {
                Stats & s = stats[i];
                if(s.cover > stats[dominant].cover) dominant = i;
                if(s.count == 0) continue;
                s.avgSpeed /= s.count;
                s.avgSize /= s.count;
                s.avgColor /= s.count;
                s.avgGeneration /= s.count;
            }
        }
};
