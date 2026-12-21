// Real-time synthesis, no audio files. Each species has its own drop sound;
// its area sets the rhythm and its genes set pitch and length.
#pragma once

#include <atomic>
#include <random>

#include "ofMain.h"
#include "Ecosystem.h"

// One short sound: a tone or noise with pitch glide and volume decay.
struct Drop {
    int species = 0;
    float freq = 0;
    float glide = 1;
    float volume = 0;
    float fade = 0;
    float phase = 0;
    float pan = 0.5;
};

struct DropStyle {
    float freq, freqRange;
    double seconds;
    float glide, volume;
};

const DropStyle dropStyles[SPECIES] = {
    {500, 600, 0.07, 2.0f, 0.35f},
    {1800, 1800, 0.012, 1.0f, 0.5f},
    {90, 90, 0.3, 0.55f, 0.6f}
};

// Atomic values: written by the app thread, read by the audio thread.
struct Voice {
    std::atomic<float> dropsPerSecond{0};
    std::atomic<float> pitch{1};
    std::atomic<float> length{1};
    std::atomic<int> births{0};
    std::atomic<int> meals{0};
};

class Sound {

    public:
        std::atomic<bool> mute{false};
        std::atomic<float> life{0};

        void setup() {
            drops.reserve(MAX_DROPS);
            ofSoundStreamSettings settings;
            settings.setOutListener(this);
            settings.sampleRate = 44100;
            settings.numOutputChannels = 2;
            settings.numInputChannels = 0;
            settings.bufferSize = 512;
            stream.setup(settings);
        }

        // Translates the ecosystem statistics into sound parameters.
        void update(const Ecosystem & ecosystem) {
            float total = 0;
            for(int s = 0; s < SPECIES; ++s) {
                const Stats & stats = ecosystem.stats[s];
                Voice & v = voices[s];
                float amount = std::min(1.0f, stats.cover * 3);
                float speed = stats.avgSpeed / 40;
                v.dropsPerSecond = (1 + 14 * amount) * speed;
                v.pitch = (1.25f - 0.5f * stats.avgColor) / sqrt(std::max(0.3f, stats.avgSize));
                v.length = 1 / std::max(0.4f, speed);
                v.births += ecosystem.births[s];
                v.meals += ecosystem.meals[s];
                total += stats.cover;
            }
            life = std::min(1.0f, total * 2);
        }

        void close() {
            stream.close();
        }

        // Audio callback: starts random drops, mixes them and soft-clips with tanh.
        void audioOut(ofSoundBuffer & buffer) {
            float rate = buffer.getSampleRate();
            std::size_t channels = buffer.getNumChannels();
            startEventDrops(rate);

            for(std::size_t i = 0; i < buffer.getNumFrames(); ++i) {
                for(int s = 0; s < SPECIES; ++s) {
                    if(randomFloat() < voices[s].dropsPerSecond / rate) startDrop(s, rate, 1, 1);
                }

                float left = 0, right = 0;
                addWater(rate, left, right);
                for(Drop & d : drops) addDrop(d, rate, left, right);
                drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop & d) { return d.volume < 0.0005f; }), drops.end());

                master += ((mute ? 0.0f : 0.8f) - master) * 0.0005f;
                left = tanh(left * master);
                right = tanh(right * master);
                buffer[i * channels] = left;
                if(channels > 1) buffer[i * channels + 1] = right;
            }
        }

    private:
        static const int MAX_DROPS = 48;

        Voice voices[SPECIES];
        std::vector<Drop> drops;
        ofSoundStream stream;
        std::mt19937 generator{7};
        float master = 0;
        float waterLeft = 0, waterRight = 0;
        float breathPhase = 0;

        float randomFloat() {
            return std::uniform_real_distribution<float>(0, 1)(generator);
        }

        // Extra sounds for births (higher) and meals (lower and louder).
        void startEventDrops(float rate) {
            for(int s = 0; s < SPECIES; ++s) {
                int births = std::min(voices[s].births.exchange(0), 6);
                int meals = std::min(voices[s].meals.exchange(0), 3);
                for(int i = 0; i < births; ++i) startDrop(s, rate, 1.4, 0.8);
                for(int i = 0; i < meals; ++i) startDrop(s, rate, 0.5, 2.2);
            }
        }

        void startDrop(int species, float rate, float pitch, float loudness) {
            if(drops.size() >= MAX_DROPS) return;
            const DropStyle & style = dropStyles[species];
            Voice & v = voices[species];
            float seconds = style.seconds * v.length;
            Drop d;
            d.species = species;
            d.pan = 0.15 + 0.7 * randomFloat();
            d.freq = (style.freq + style.freqRange * randomFloat()) * v.pitch * pitch;
            d.glide = pow(style.glide, 1 / (seconds * rate));
            d.volume = style.volume * loudness;
            d.fade = pow(0.001f, 1 / (seconds * rate));
            drops.push_back(d);
        }

        void addDrop(Drop & d, float rate, float & left, float & right) {
            d.phase = fmod(d.phase + d.freq / rate, 1.0f);
            d.freq *= d.glide;
            d.volume *= d.fade;

            float wave = sin(d.phase * TWO_PI);
            if(d.species == 1) wave *= randomFloat() * 2 - 1;
            if(d.species == 2) wave = 0.8f * wave + 0.2f * sin(d.phase * TWO_PI * 2);

            float sample = wave * d.volume;
            left += sample * (1 - d.pan);
            right += sample * d.pan;
        }

        // Background water: filtered noise with a slow breathing volume.
        void addWater(float rate, float & left, float & right) {
            breathPhase = fmod(breathPhase + 0.12f / rate, 1.0f);
            float breath = 0.6f + 0.4f * sin(breathPhase * TWO_PI);
            waterLeft = waterLeft * 0.997f + (randomFloat() * 2 - 1) * 0.02f;
            waterRight = waterRight * 0.997f + (randomFloat() * 2 - 1) * 0.02f;
            float volume = 0.6f * life * breath;
            left += waterLeft * volume;
            right += waterRight * volume;
        }
};
