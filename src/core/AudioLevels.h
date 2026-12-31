#pragma once

// The plain logic of the Remote API's "audio.measure" operation: its strings and limits, the transport / bounds gates,
// the one-pass render plan (bus 0: the finished Master; every positive bus: the post-fader insert tap of that mixer
// track), the tick range resolution and the readings (sample peak dBFS, clipped channel samples, BS.1770 gated
// integrated loudness) built on loudness::Meter with its true-peak estimator off. No JUCE: tested in
// tests/AudioLevelsTests.inc.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "core/Loudness.h"

namespace lynx::audiolevels
{
inline constexpr const char* operationName = "audio.measure";
inline constexpr const char* busyMessage = "Stop playback and recording before measuring audio levels";
inline constexpr const char* failureMessage = "Could not measure audio levels; the project was not changed";
inline constexpr const char* pairMessage = "fromTick and toTick must be supplied together";
inline constexpr const char* rangeMessage = "fromTick and toTick must satisfy 0 <= fromTick < toTick <= song length";
// JSON numbers stay integral to 2^53 − 1
inline constexpr std::int64_t maxTick = 9007199254740991LL;

// true only when both presence flags are equal
inline bool boundsArePaired (bool hasFrom, bool hasTo) noexcept { return hasFrom == hasTo; }
// measurement needs a quiet transport
inline bool transportAllowsMeasurement (bool playing, bool recording) noexcept { return ! playing && ! recording; }

// every mixer index after 0 (the Master), ascending; empty for mixer sizes 0 and 1
inline std::vector<int> trackIndices (std::size_t mixerSize)
{
    std::vector<int> indices;
    for (std::size_t t = 1; t < mixerSize; ++t)
        indices.push_back ((int) t);
    return indices;
}

// exactly one graph render: bus 0 is the finished Master, each positive bus the post-fader insert tap of that track
struct RenderPlan
{
    int renderPasses = 1;
    std::vector<int> buses; // 0 = finished Master, >0 = post-fader insert tap
};

inline RenderPlan makeRenderPlan (std::size_t mixerSize)
{
    RenderPlan plan;
    plan.buses.push_back (0);
    for (const auto t : trackIndices (mixerSize))
        plan.buses.push_back (t);
    return plan;
}

struct Reading
{
    double peakDbfs;
    std::uint64_t clippedSamples;
    double integratedLufs;
};

// A fresh loudness::Meter (true peak off: the interpolation filters are the expensive part and no dBTP is reported)
// with the peak and the clip count beside it. `reading()` does not reset it; every call starts fresh.
class LevelMeter
{
public:
    explicit LevelMeter (double sampleRate) : meter (std::make_unique<loudness::Meter>())
    {
        meter->setTruePeakEnabled (false);
        meter->prepare (sampleRate);
    }

    void push (const float* left, const float* right, int frames) noexcept
    {
        for (int i = 0; i < frames; ++i)
        {
            const auto a = std::abs (left[i]), b = std::abs (right[i]);
            peak = std::max (peak, (double) std::max (a, b));
            clipped += (std::uint64_t) (a >= 1.0f) + (std::uint64_t) (b >= 1.0f); // left and right count separately
        }
        meter->process (left, right, frames);
    }

    Reading reading() const noexcept
    {
        return { peak > silencePeak ? 20.0 * std::log10 (peak) : loudness::silence, clipped, meter->integratedLoudness() };
    }

private:
    static constexpr double silencePeak = 0.000001; // a peak at or under this is reported as −120 dBFS
    std::unique_ptr<loudness::Meter> meter;
    double peak = 0.0;
    std::uint64_t clipped = 0;
};

// one call over `frames` stereo frames (null pointers with 0 frames: the silence reading)
inline Reading measure (const float* left, const float* right, int frames, double sampleRate)
{
    LevelMeter meter (sampleRate);
    if (frames > 0 && left != nullptr && right != nullptr)
        meter.push (left, right, frames);
    return meter.reading();
}

struct TickRange
{
    std::int64_t from, to;
    bool wholeSong;
};

// the half-open [from, to) to measure, or false leaving `out` unchanged: a song of no length, and any range that is
// not 0 <= from < to <= songLength, is refused
inline bool resolveTickRange (bool wholeSong, std::int64_t from, std::int64_t to, std::int64_t songLength, TickRange& out) noexcept
{
    if (songLength <= 0)
        return false;
    if (wholeSong)
    {
        out = { 0, songLength, true };
        return true;
    }
    if (from < 0 || from >= to || to > songLength)
        return false;
    out = { from, to, false };
    return true;
}
} // namespace lynx::audiolevels