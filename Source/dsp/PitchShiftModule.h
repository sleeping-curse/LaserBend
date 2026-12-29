#pragma once
#include <algorithm>

namespace laserbend {

// Static transposer: only computes semitones, no audio. 20 ms linear glide on change.
class PitchShiftModule {
public:
    void prepare(double sampleRate) { step = 24.0 / (0.020 * sampleRate); current = target; }
    void setSemitones(double st) { target = st; }
    void snap() { current = target; }
    double next() {
        if (current < target) current = std::min(target, current + step);
        else if (current > target) current = std::max(target, current - step);
        return current;
    }
private:
    double step = 1.0, current = 0.0, target = 0.0;
};

} // namespace laserbend
