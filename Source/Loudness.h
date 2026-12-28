#pragma once
#include <cmath>
// Output loudness: boost into a linked stereo peak limiter (instant attack, smooth release).
struct Loudness {
    float env = 0.0f, rel = 0.9998f;
    void prepare(double sampleRate) { env = 0.0f; rel = (float) std::exp(-1.0 / (0.12 * sampleRate)); }
    static float gainFromDb(float db) { return std::pow(10.0f, db / 20.0f); }
    void process(float& l, float& r, float boost) {
        l *= boost; r *= boost;
        const float a = std::fabs(l), b = std::fabs(r), peak = a > b ? a : b;
        env = peak > env ? peak : env * rel;
        if (env > 0.97f) { const float g = 0.97f / env; l *= g; r *= g; }
    }
};
