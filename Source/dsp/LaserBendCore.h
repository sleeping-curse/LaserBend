#pragma once
#include <cmath>
#include "OnsetDetector.h"
#include "PitchEngine.h"
#include "PitchShiftModule.h"
#include "LaserBendModule.h"

namespace laserbend {

// Dry detection -> (static semitones + bend semitones) -> one resynthesis.
class LaserBendCore {
public:
    void prepare(double sampleRate) {
        shift.prepare(sampleRate); bend.prepare(sampleRate);
        onset.prepare(sampleRate); engine.prepare(sampleRate);
    }
    void setParameters(int octaveChoice /* -2, -1, 0, +1, +2 */, bool up, double amountSt, double timeMs) {
        shiftTarget = 24.0 * octaveChoice;
        shift.setSemitones(shiftTarget);
        bend.set(up, amountSt, timeMs);
    }
    void snapParameters() { shift.snap(); bend.reset(); }
    bool processFrame(float* frame, int channels) {
        const bool hit = onset.process(frame[0]);
        if (hit) { bend.trigger(); engine.resync(); }
        const double st = shift.next();
        const bool bypass = st == 0.0 && shiftTarget == 0.0 && !bend.isActive();
        engine.processFrame(frame, channels, std::exp2((st + bend.next()) / 12.0), bypass);
        return hit;
    }
    const PitchEngine& getEngine() const { return engine; }
private:
    OnsetDetector onset; PitchShiftModule shift; LaserBendModule bend; PitchEngine engine;
    double shiftTarget = 0.0;
};

} // namespace laserbend
