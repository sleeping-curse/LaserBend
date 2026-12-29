#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace laserbend {

// YIN on a 4x-ish decimated copy of the dry signal, refined at full rate.
class PeriodEstimator {
public:
    void prepare(double sampleRate) {
        sr = sampleRate;
        dec = std::max(1, (int) std::lround(sr / 12000.0));
        const double dsr = sr / dec;
        tauMin = std::max(2, (int) (dsr / 1300.0));
        tauMax = (int) std::ceil(dsr / 40.0);
        small.assign(4096, 0.0f);
        full.assign(16384, 0.0f);
        work.assign(2 * (size_t) tauMax + 2, 0.0f);
        cmnd.assign((size_t) tauMax + 2, 1.0f);
        a = 1.0f - (float) std::exp(-2.0 * 3.14159265358979 * 2500.0 / sr);
        reset();
    }
    void reset() {
        std::fill(small.begin(), small.end(), 0.0f);
        std::fill(full.begin(), full.end(), 0.0f);
        lp1 = lp2 = lp3 = 0.0f;
        sw = fw = 0; phase = 0; hop = 0;
        period = sr * 0.01;
        voiced = false;
    }
    void push(float x) {
        full[fw++ & (full.size() - 1)] = x;
        lp1 += a * (x - lp1); lp2 += a * (lp1 - lp2); lp3 += a * (lp2 - lp3);
        if (++phase >= dec) { phase = 0; small[sw++ & (small.size() - 1)] = lp3; }
        if (++hop >= 256) { hop = 0; analyse(); }
    }
    double getPeriod() const { return period; }
    bool isVoiced() const { return voiced; }

private:
    void analyse() {
        const size_t n = 2 * (size_t) tauMax;
        const int minW = tauMax * 2 / 3;   // short lags need little new audio
        if (sw < n) return;
        float energy = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            work[i] = small[(sw - n + i) & (small.size() - 1)];
            energy += work[i] * work[i];
        }
        if (energy / (float) n < 1.0e-7f) { voiced = false; return; }
        float running = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau) {
            float d = 0.0f;
            // window grows with the lag, so a new high note is measured quickly
            const int W = std::max(minW, tau);
            for (int i = 0; i < W; ++i) {
                const float e = work[n - W + i] - work[n - W + i - tau];
                d += e * e;
            }
            d /= (float) W;
            running += d;
            cmnd[(size_t) tau] = running > 0.0f ? d * (float) tau / running : 1.0f;
        }
        int best = -1;
        for (int t = tauMin; t < tauMax; ++t)
            if (cmnd[(size_t) t] < 0.15f) {
                while (t + 1 < tauMax && cmnd[(size_t) t + 1] < cmnd[(size_t) t]) ++t;
                best = t; break;
            }
        if (best < 0) { voiced = false; return; }
        refine(best * dec);
    }
    void refine(int centre) {
        const int W = std::min(centre * 2, 2400);
        const int lo = std::max(2, centre - dec - 1), hi = centre + dec + 1;
        if (fw < (size_t) (W + hi + 1)) return;
        auto diff = [&](int tau) {
            float d = 0.0f;
            for (int i = 0; i < W; ++i) {
                const size_t p = fw - 1 - (size_t) i;
                const float e = full[p & (full.size() - 1)] - full[(p - (size_t) tau) & (full.size() - 1)];
                d += e * e;
            }
            return d;
        };
        int best = lo; float bd = diff(lo);
        for (int t = lo + 1; t <= hi; ++t) { const float d = diff(t); if (d < bd) { bd = d; best = t; } }
        const float l = diff(best - 1), r = diff(best + 1);
        const float den = l - 2.0f * bd + r;
        const float off = den > 0.0f ? std::clamp(0.5f * (l - r) / den, -0.5f, 0.5f) : 0.0f;
        period = best + off;
        voiced = true;
    }
    double sr = 48000.0, period = 480.0;
    int dec = 4, tauMin = 9, tauMax = 300, phase = 0, hop = 0;
    float a = 0.5f, lp1 = 0, lp2 = 0, lp3 = 0;
    size_t sw = 0, fw = 0;
    bool voiced = false;
    std::vector<float> small, full, work, cmnd;
};

} // namespace laserbend
