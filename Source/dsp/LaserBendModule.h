#pragma once
#include <algorithm>

namespace laserbend {

// Only computes semitones: 0 at the attack, linear to +/-amount in `time`, then holds.
class LaserBendModule {
public:
    void prepare(double sampleRate) { sr = sampleRate; reset(); }
    void reset() { progress = 0.0; triggered = false; smoothed = target; }
    void set(bool up, double amountSt, double timeMs) {
        target = (up ? 1.0 : -1.0) * std::clamp(amountSt, 0.0, 36.0);
        increment = 1000.0 / (std::clamp(timeMs, 10.0, 5000.0) * sr);
    }
    void trigger() { triggered = true; progress = 0.0; smoothed = target; }
    bool isActive() const { return triggered && (target != 0.0 || smoothed != 0.0); }
    double next() {
        if (!triggered) return 0.0;
        const double step = 72.0 / (0.020 * sr);        // 20 ms de-click on knob moves
        smoothed += std::clamp(target - smoothed, -step, step);
        const double st = smoothed * progress;
        progress = std::min(1.0, progress + increment);
        return st;
    }
private:
    double sr = 48000.0, progress = 0.0, increment = 0.0, target = 0.0, smoothed = 0.0;
    bool triggered = false;
};

} // namespace laserbend
