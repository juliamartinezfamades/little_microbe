#pragma once

#include <atomic>

#include "ofMain.h"
#include "Ecosystem.h"

struct Voice {
    std::atomic<float> wantedVolume{0};
    std::atomic<float> wantedPitch{0};
    std::atomic<float> wantedPulse{0};
    float volume = 0;
    float pitch = 0;
    float phase = 0;
    float pulsePhase = 0;
};

class Sound {

    public:
        std::atomic<bool> mute{false};

        void setup() {
            for(int s = 0; s < SPECIES; ++s) voices[s].pitch = notes[s];

            ofSoundStreamSettings settings;
            settings.setOutListener(this);
            settings.sampleRate = 44100;
            settings.numOutputChannels = 2;
            settings.numInputChannels = 0;
            settings.bufferSize = 512;
            stream.setup(settings);
        }

        void update(const Ecosystem & ecosystem) {
            for(int s = 0; s < SPECIES; ++s) {
                const Stats & stats = ecosystem.stats[s];
                voices[s].wantedVolume = sqrt(std::min(1.0f, stats.cover * 3));
                voices[s].wantedPitch = notes[s] * stats.avgSpeed / 40;
                voices[s].wantedPulse = ofMap(stats.avgSize, 0.5, 2, 6, 0.5, true);
            }
        }

        void close() {
            stream.close();
        }

        void audioOut(ofSoundBuffer & buffer) {
            float rate = buffer.getSampleRate();
            std::size_t channels = buffer.getNumChannels();
            for(std::size_t i = 0; i < buffer.getNumFrames(); ++i) {
                float mix = 0;
                for(int s = 0; s < SPECIES; ++s) mix += nextSample(s, rate);
                for(std::size_t c = 0; c < channels; ++c) buffer[i * channels + c] = mix * 0.15f;
            }
        }

    private:
        const float notes[SPECIES] = {110, 220, 330};
        Voice voices[SPECIES];
        ofSoundStream stream;

        float nextSample(int species, float rate) {
            Voice & v = voices[species];
            float wantedVolume = mute ? 0.0f : v.wantedVolume.load();
            v.volume += (wantedVolume - v.volume) * 0.0005f;
            v.pitch += (v.wantedPitch - v.pitch) * 0.0005f;
            v.phase = fmod(v.phase + v.pitch / rate, 1.0f);
            v.pulsePhase = fmod(v.pulsePhase + v.wantedPulse / rate, 1.0f);

            float pulse = 0.7f + 0.3f * sin(v.pulsePhase * TWO_PI);
            return getWave(species, v.phase) * v.volume * pulse;
        }

        float getWave(int species, float phase) {
            if(species == 0) return sin(phase * TWO_PI);
            if(species == 1) return 4 * fabs(phase - 0.5f) - 1;
            return 0.5f * tanh(4 * sin(phase * TWO_PI));
        }
};
