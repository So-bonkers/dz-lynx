// WP-2046: the audio-level measurement logic (core/AudioLevels.h), the true-peak switch of the loudness meter
// (core/Loudness.h) and the export preparation the operation's song copy goes through (core/ExportOptions.h).

#include "core/AudioLevels.h"
#include "core/ExportOptions.h"
#include "core/Loudness.h"
#include "core/Song.h"

#include <cmath>
#include <string>
#include <vector>

namespace audioLevelsTests
{
inline void sine (std::vector<float>& x, int n, double sr, double hz, double amp)
{
    x.resize ((std::size_t) n);
    for (int i = 0; i < n; ++i)
        x[(std::size_t) i] = (float) (amp * std::sin (2.0 * M_PI * hz * i / sr));
}
} // namespace audioLevelsTests

TEST (audiolevels_operation_strings_and_limits)
{
    using namespace lynx::audiolevels;
    CHECK (std::string (operationName) == "audio.measure");
    CHECK (std::string (busyMessage) == "Stop playback and recording before measuring audio levels");
    CHECK (std::string (failureMessage) == "Could not measure audio levels; the project was not changed");
    CHECK (std::string (pairMessage) == "fromTick and toTick must be supplied together");
    CHECK (std::string (rangeMessage) == "fromTick and toTick must satisfy 0 <= fromTick < toTick <= song length");
    CHECK (maxTick == 9007199254740991LL);
}

TEST (audiolevels_gates)
{
    using namespace lynx::audiolevels;
    CHECK (boundsArePaired (true, true) && boundsArePaired (false, false)); // paired: both or neither
    CHECK (! boundsArePaired (true, false) && ! boundsArePaired (false, true));
    CHECK (transportAllowsMeasurement (false, false));
    CHECK (! transportAllowsMeasurement (true, false));
    CHECK (! transportAllowsMeasurement (false, true));
    CHECK (! transportAllowsMeasurement (true, true));
}

TEST (audiolevels_render_plan_and_track_indices)
{
    using namespace lynx::audiolevels;
    CHECK (trackIndices (0).empty());
    CHECK (trackIndices (1).empty());
    const auto four = trackIndices (4);
    CHECK (four.size() == 3 && four[0] == 1 && four[1] == 2 && four[2] == 3);
    const auto seventeen = trackIndices (17);
    CHECK (seventeen.size() == 16);
    for (std::size_t k = 0; k < seventeen.size(); ++k)
        CHECK (seventeen[k] == (int) k + 1);

    for (const std::size_t size : { (std::size_t) 0, (std::size_t) 1 })
    {
        const auto plan = makeRenderPlan (size);
        CHECK (plan.renderPasses == 1 && plan.buses.size() == 1 && plan.buses[0] == 0);
    }
    const auto plan4 = makeRenderPlan (4);
    CHECK (plan4.renderPasses == 1 && plan4.buses.size() == 4);
    CHECK (plan4.buses[0] == 0 && plan4.buses[1] == 1 && plan4.buses[2] == 2 && plan4.buses[3] == 3);
    const auto plan17 = makeRenderPlan (17);
    CHECK (plan17.renderPasses == 1 && plan17.buses.size() == 17);
    for (std::size_t k = 0; k < plan17.buses.size(); ++k)
        CHECK (plan17.buses[k] == (int) k);
}

TEST (audiolevels_stereo_fixture)
{
    const std::vector<float> left { 0.5f, -1.0f, 2.0f, 0.0f, -0.25f };
    const std::vector<float> right { 0.25f, 1.0f, -0.5f, 0.0f, 0.75f };
    const auto reading = lynx::audiolevels::measure (left.data(), right.data(), 5, 48000.0);
    CHECK (std::abs (reading.peakDbfs - 20.0 * std::log10 (2.0)) < 0.00001);
    CHECK (reading.clippedSamples == 3);
    // (no gated 400 ms block in five frames)
    CHECK (reading.integratedLufs == -120.0);
}

TEST (audiolevels_clip_boundary_and_peak_floor)
{
    const std::vector<float> left { 0.999999f, 1.0f, 1.000001f, -1.0f, -1.000001f };
    const std::vector<float> right (5, 0.0f);
    CHECK (lynx::audiolevels::measure (left.data(), right.data(), 5, 48000.0).clippedSamples == 4);

    for (const auto peak : { 0.000001f, 0.0000009f })
    {
        const std::vector<float> samples { peak, 0.0f, 0.0f, 0.0f };
        const std::vector<float> zeros (4, 0.0f);
        CHECK (lynx::audiolevels::measure (samples.data(), zeros.data(), 4, 48000.0).peakDbfs == -120.0);
    }
    const std::vector<float> above { 0.000002f, 0.0f, 0.0f, 0.0f };
    const std::vector<float> zeros (4, 0.0f);
    CHECK (std::abs (lynx::audiolevels::measure (above.data(), zeros.data(), 4, 48000.0).peakDbfs
                      - 20.0 * std::log10 (0.000002)) < 0.00001);
}

TEST (audiolevels_silence_and_zero_frames)
{
    const std::vector<float> zeros (16, 0.0f);
    const auto reading = lynx::audiolevels::measure (zeros.data(), zeros.data(), 16, 48000.0);
    CHECK (reading.peakDbfs == -120.0 && reading.clippedSamples == 0 && reading.integratedLufs == -120.0);
    const auto nothing = lynx::audiolevels::measure (nullptr, nullptr, 0, 48000.0);
    CHECK (nothing.peakDbfs == -120.0 && nothing.clippedSamples == 0 && nothing.integratedLufs == -120.0);
}

TEST (audiolevels_integrated_lufs_conformance)
{
    // EBU Tech 3341 case 1: a stereo 1 kHz sine at −23 dBFS measures −23.0 LUFS
    const double sr = 48000.0;
    std::vector<float> left, right;
    audioLevelsTests::sine (left, (int) (20 * sr), sr, 1000.0, std::pow (10.0, -23.0 / 20.0));
    right = left;
    const auto reading = lynx::audiolevels::measure (left.data(), right.data(), (int) left.size(), sr);
    CHECK (std::abs (reading.integratedLufs + 23.0) < 0.1);
    CHECK (reading.clippedSamples == 0);
}

TEST (audiolevels_chunked_feed_matches_one_call)
{
    const double sr = 48000.0;
    std::vector<float> left, right;
    audioLevelsTests::sine (left, (int) (2 * sr), sr, 1000.0, std::pow (10.0, -14.0 / 20.0));
    right = left;
    // a few samples over full scale, so the clip count is not trivially zero
    for (int i = 5000; i < 5010; ++i)
        left[(std::size_t) i] = 1.25f;

    lynx::audiolevels::LevelMeter whole (sr);
    whole.push (left.data(), right.data(), (int) left.size());

    lynx::audiolevels::LevelMeter chunked (sr);
    int at = 0;
    for (const int chunk : { 137, 4800, 1, 9600, 333, 12000 })
    {
        const auto n = std::min (chunk, (int) left.size() - at);
        chunked.push (left.data() + at, right.data() + at, n);
        at += n;
    }
    chunked.push (left.data() + at, right.data() + at, (int) left.size() - at);

    const auto a = whole.reading(), b = chunked.reading();
    CHECK (std::abs (a.integratedLufs - b.integratedLufs) < 0.000000001);
    CHECK (std::abs (a.peakDbfs - b.peakDbfs) < 0.000000001);
    CHECK (a.clippedSamples == b.clippedSamples && a.clippedSamples == 10);
    // (repeated readings do not reset a meter)
    const auto again = chunked.reading();
    CHECK (again.integratedLufs == b.integratedLufs && again.clippedSamples == b.clippedSamples);
}

TEST (audiolevels_fresh_meter_per_call)
{
    const std::vector<float> left { 1.0f, 1.0f, 1.0f };
    const std::vector<float> right { -1.0f, 0.0f, 0.5f };
    const auto first = lynx::audiolevels::measure (left.data(), right.data(), 3, 48000.0);
    CHECK (first.clippedSamples == 4);
    CHECK (first.peakDbfs == 0.0);
    const std::vector<float> zeros (3, 0.0f);
    const auto next = lynx::audiolevels::measure (zeros.data(), zeros.data(), 3, 48000.0);
    CHECK (next.clippedSamples == 0 && next.peakDbfs == -120.0);
}

TEST (audiolevels_tick_range_resolution)
{
    using namespace lynx::audiolevels;
    TickRange out { 7, 9, false };
    CHECK (resolveTickRange (true, 0, 0, 100, out) && out.from == 0 && out.to == 100 && out.wholeSong);
    out = { 7, 9, false };
    CHECK (resolveTickRange (false, 0, 100, 100, out) && out.from == 0 && out.to == 100 && ! out.wholeSong);
    out = { 7, 9, false };
    CHECK (resolveTickRange (false, 1, 2, 100, out) && out.from == 1 && out.to == 2 && ! out.wholeSong);
    // (every rejected resolution leaves the output unchanged)
    for (const auto [from, to] : { std::pair<std::int64_t, std::int64_t> { -1, 2 }, { 2, 2 }, { 3, 2 }, { 0, 101 }, { 100, 101 } })
    {
        out = { 7, 9, false };
        CHECK (! resolveTickRange (false, from, to, 100, out));
        CHECK (out.from == 7 && out.to == 9 && ! out.wholeSong);
    }
    out = { 7, 9, false };
    CHECK (! resolveTickRange (true, 0, 0, 0, out) && ! resolveTickRange (false, 0, 1, 0, out));
    CHECK (out.from == 7 && out.to == 9 && ! out.wholeSong);
}

TEST (audiolevels_true_peak_switch)
{
    // 2048 samples alternating +0.75 / −0.75, stereo, at 48 kHz
    const int n = 2048;
    std::vector<float> left ((std::size_t) n), right ((std::size_t) n);
    for (int i = 0; i < n; ++i)
    {
        left[(std::size_t) i] = i % 2 == 0 ? 0.75f : -0.75f;
        right[(std::size_t) i] = left[(std::size_t) i];
    }
    lynx::loudness::Meter off;
    off.setTruePeakEnabled (false);
    off.prepare (48000.0);
    off.process (left.data(), right.data(), n);
    CHECK (off.truePeakDb() == off.samplePeakDb());
    CHECK (off.samplePeakDb() > -120.0);

    lynx::loudness::Meter on; // (the default: the true-peak estimator runs)
    on.prepare (48000.0);
    on.process (left.data(), right.data(), n);
    CHECK (on.truePeakDb() > off.samplePeakDb() + 1.0);
}

TEST (audiolevels_render_length_follows_the_range)
{
    using namespace lynx;
    auto song = Song::makeDefault();
    song.bpm = 120.0;
    Clip a;
    a.pattern = 0;
    a.start = 0;
    a.length = 1920; // one second at 120 bpm (ppq 960)
    song.playlist = { a };
    std::int64_t music = 0, loop = 0;
    const auto whole = exportopts::makeRenderSong (song, {}, 0, music, loop);
    CHECK (music == 1920);
    CHECK (std::abs (whole.secondsForTicks (music) - 1.0) < 0.000001);

    exportopts::Options o;
    o.range = exportopts::Range::selection;
    song.loopStart = 480;
    song.loopEnd = 1440; // half a second of music
    const auto sel = exportopts::makeRenderSong (song, o, 0, music, loop);
    CHECK (music == 960);
    CHECK (std::abs (sel.secondsForTicks (music) - 0.5) < 0.000001);
    // (the source song keeps its bounds and its whole playlist)
    CHECK (song.loopStart == 480 && song.loopEnd == 1440 && song.playlist.size() == 1);
}

TEST (audiolevels_copy_check_fixture)
{
    using namespace lynx;
    auto song = Song::makeDefault();
    auto& pattern = song.patterns[0];
    pattern.notes.clear();
    Note note;
    note.length = 480;
    pattern.notes.push_back (note);
    pattern.lengthTicks = 960;
    Clip a;
    a.pattern = 0;
    a.start = 0;
    a.length = 960;
    song.playlist = { a };
    song.loopStart = 240;
    song.loopEnd = 720; // the 480-tick selection

    const auto channelsBefore = song.channels.size(), mixerBefore = song.mixer.size();
    const auto patternsBefore = song.patterns.size(), playlistBefore = song.playlist.size();

    exportopts::Options o;
    o.range = exportopts::Range::selection;
    std::int64_t music = 0, loop = 0;
    const auto copy = exportopts::makeRenderSong (song, o, 0, music, loop);
    CHECK (! copy.playlist.empty());
    CHECK (music == 480);
    if (! copy.playlist.empty())
        CHECK (copy.playlist[0].start == 0 && copy.playlist[0].length == 480 && copy.playlist[0].offset == 240);
    // (the source song is untouched: channels, mixer, playlist, patterns and loop bounds)
    CHECK (song.channels.size() == channelsBefore && song.mixer.size() == mixerBefore);
    CHECK (song.patterns.size() == patternsBefore && song.playlist.size() == playlistBefore);
    CHECK (song.patterns[0].notes.size() == 1 && song.patterns[0].notes[0].length == 480);
    CHECK (song.patterns[0].lengthTicks == 960);
    CHECK (song.playlist[0].length == 960);
    CHECK (song.loopStart == 240 && song.loopEnd == 720);
}