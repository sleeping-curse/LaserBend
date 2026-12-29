#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace laserbend {

// A new attack is a peak clearly above every peak of the last ~30 ms.
// Run on the signal and on its first difference (pick transient).
class OnsetDetector {
public:
    void prepare(double sampleRate) {
        blockLen = std::max(1, (int) std::lround(sampleRate * 0.001));
        deadTime = (int) (0.025 * sampleRate);
        reset();
    }
    void reset() {
        level.fill(0.0f); edge.fill(0.0f);
        curLevel = curEdge = refLevel = refEdge = last = 0.0f;
        head = count = 0; dead = 0;
    }
    bool process(float x) {
        const float a = std::abs(x), d = std::abs(x - last);
        last = x;
        bool hit = false;
        if (dead > 0) --dead;
        else if (a > kFloor && (a > kRise * refLevel || (d > kRise * refEdge && d > 0.002f && a > 0.7f * refLevel))) {
            hit = true; dead = deadTime;
        }
        curLevel = std::max(curLevel, a); curEdge = std::max(curEdge, d);
        if (++count >= blockLen) {
            level[(size_t) head] = curLevel; edge[(size_t) head] = curEdge;
            head = (head + 1) % kBlocks; count = 0; curLevel = curEdge = 0.0f;
            refLevel = refEdge = 0.0f;
            for (int age = 4; age < kBlocks; ++age) {           // skip the newest 3 ms
                const size_t i = (size_t) ((head - age + kBlocks) % kBlocks);
                refLevel = std::max(refLevel, level[i]); refEdge = std::max(refEdge, edge[i]);
            }
        }
        return hit;
    }
private:
    static constexpr int kBlocks = 33;
    static constexpr float kRise = 1.6f, kFloor = 0.006f;   // about +4 dB, -44 dBFS
    std::array<float, kBlocks> level {}, edge {};
    float curLevel = 0, curEdge = 0, refLevel = 0, refEdge = 0, last = 0;
    int blockLen = 48, deadTime = 1200, head = 0, count = 0, dead = 0;
};

} // namespace laserbend
