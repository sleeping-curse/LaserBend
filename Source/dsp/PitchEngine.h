#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "PeriodEstimator.h"

namespace laserbend {

// Single resynthesis stage: variable-rate read of a ring buffer, with
// crossfaded jumps of a whole number of periods.
class PitchEngine {
public:
    static constexpr int kMaxChannels = 2;

    void prepare(double sampleRate) {
        estimator.prepare(sampleRate);
        attackFade = (int) (0.003 * sampleRate);
        size_t size = 1; while (size < (size_t) (sampleRate * 0.5)) size <<= 1;
        for (auto& b : buffer) b.assign(size, 0.0f);
        mask = size - 1;
        table.resize((size_t) (kZeros * kRes) + 2);
        const double pi = 3.14159265358979323846;
        for (size_t i = 0; i < table.size(); ++i) {
            const double x = (double) i / kRes;
            const double u = std::min(1.0, x / kZeros);
            const double win = 0.42 + 0.5 * std::cos(pi * u) + 0.08 * std::cos(2 * pi * u);
            table[i] = (float) ((x == 0.0 ? 1.0 : std::sin(pi * x) / (pi * x)) * win);
        }
        reset();
    }
    void reset() {
        estimator.reset();
        for (auto& b : buffer) std::fill(b.begin(), b.end(), 0.0f);
        w = 0; delay = 0.0; oldDelay = 0.0; fadePos = fadeLen = 0;
        pendingResync = false;
    }
    // New attack: drop the accumulated delay so the new note is heard at once.
    void resync() { pendingResync = true; }
    double getDelaySamples() const { return delay; }
    double getPeriodSamples() const { return estimator.getPeriod(); }
    // In place. ratio = output pitch / input pitch, constant for this sample.
    void processFrame(float* frame, int channels, double ratio, bool bypass) {
        ++w;
        // Detection uses the first channel only (no cancellation from summing).
        estimator.push(frame[0]);
        for (int c = 0; c < channels; ++c) buffer[c][(size_t) w & mask] = frame[c];

        const double P = estimator.getPeriod();   // last reliable value is held
        const double fc = ratio > 1.0 ? 1.0 / ratio : 1.0;
        const int len = (int) std::max(8.0, std::min(P * 0.25, 0.25 * P / std::max(1.0e-6, std::abs(ratio - 1.0))));
        const double guard = kZeros / fc + std::max(0.0, ratio - 1.0) * len + 1.0;

        if (pendingResync && bypass && delay == 0.0) pendingResync = false;
        if (pendingResync) {
            pendingResync = false;
            if (fadePos < fadeLen && fadePos < fadeLen / 2) delay = oldDelay;   // keep the louder head
            jump(bypass ? 0.0 : guard + std::max(0.0, ratio - 1.0) * len, attackFade);
        }
        if (fadePos >= fadeLen) {
            // A head must survive its own fade-in and fade-out without reading ahead.
            const double need = guard + std::max(0.0, ratio - 1.0) * len;
            if (bypass) { if (delay != 0.0) jump(0.0, len); }
            else if (delay < guard) jump(delay + P * std::max(1.0, std::ceil((need - delay) / P)), len);
            else if (delay > need + 2.0 * P) jump(delay - P * std::floor((delay - need) / P), len);
        }
        const bool fading = fadePos < fadeLen;
        const float g = fading ? 0.5f - 0.5f * std::cos(3.14159265f * (float) (fadePos + 1) / (float) (fadeLen + 1)) : 1.0f;
        for (int c = 0; c < channels; ++c) {
            float y = read(c, delay, fc);
            if (fading) y = g * y + (1.0f - g) * read(c, oldDelay, fc);
            frame[c] = y;
        }
        if (fading) { ++fadePos; if (oldDelay != 0.0 || !bypass) oldDelay += 1.0 - ratio; }
        if (!(bypass && delay == 0.0)) delay += 1.0 - ratio;
    }

private:
    static constexpr int kZeros = 12, kRes = 512;

    void jump(double newDelay, int len) {
        oldDelay = delay; delay = newDelay; fadePos = 0; fadeLen = len;
    }
    float read(int c, double d, double fc) const {
        const auto& b = buffer[c];
        if (d == 0.0) return b[(size_t) w & mask];          // bit-exact path
        const double pos = (double) w - d;
        const double half = kZeros / fc;
        const int64_t first = (int64_t) std::ceil(pos - half);
        const int64_t last = (int64_t) std::floor(pos + half);
        float sum = 0.0f, norm = 0.0f;
        for (int64_t i = first; i <= last; ++i) {
            const float x = (float) (std::abs(pos - (double) i) * fc * kRes);
            const int k = std::min((int) x, kZeros * kRes);
            const float h = table[(size_t) k] + (x - (float) k) * (table[(size_t) k + 1] - table[(size_t) k]);
            sum += h * b[(size_t) std::min(i, w) & mask];
            norm += h;
        }
        return sum / norm;
    }

    PeriodEstimator estimator;
    std::vector<float> buffer[kMaxChannels], table;
    size_t mask = 0;
    int64_t w = 0;
    double delay = 0.0, oldDelay = 0.0;
    int fadePos = 0, fadeLen = 0, attackFade = 144;
    bool pendingResync = false;
};

} // namespace laserbend
