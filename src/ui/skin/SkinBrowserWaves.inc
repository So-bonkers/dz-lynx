// The small waveform and length of the sample rows under a drawn theme. Included by ui/BrowserComponent.cpp.
// A worker reads only the files the list shows now: each paint replaces the queue, so what scrolled away or left with
// its folder is dropped. A file is sampled at 34 places (not decoded whole), so a long file costs what a short one does.

namespace
{
constexpr int rowWaveColumns = 34;

struct RowWave
{
    std::array<float, rowWaveColumns> peaks {};
    double seconds = 0.0; // 0: the file could not be read (nothing is shown)
};

juce::String rowLength (double seconds)
{
    if (seconds <= 0.0)
        return {};
    if (seconds < 60.0)
        return juce::String (seconds, 2) + " s";
    const auto whole = (int) seconds;
    return juce::String (whole / 60) + ":" + juce::String (whole % 60).paddedLeft ('0', 2);
}

class RowWaves final : private juce::Thread,
                       private juce::AsyncUpdater
{
public:
    explicit RowWaves (std::function<void()> ready) : juce::Thread ("Browser row waveforms"), onReady (std::move (ready))
    {
        registerAudioFormats (formats);
        startThread (juce::Thread::Priority::low);
    }

    ~RowWaves() override
    {
        signalThreadShouldExit();
        notify();
        stopThread (4000);
        cancelPendingUpdate();
    }

    // nullptr: not read yet
    std::shared_ptr<const RowWave> find (const juce::String& path) const
    {
        const juce::ScopedLock lock (guard);
        const auto found = done.find (path);
        return found != done.end() ? found->second : nullptr;
    }

    // the files the list shows that find() does not have; they replace what was still waiting
    void want (const juce::StringArray& paths)
    {
        {
            const juce::ScopedLock lock (guard);
            waiting.clear();
            for (const auto& path : paths)
                if (path != reading && done.count (path) == 0)
                    waiting.push_back (path);
            if (waiting.empty())
                return;
        }
        notify();
    }

    void clear()
    {
        const juce::ScopedLock lock (guard);
        done.clear();
        order.clear();
        waiting.clear();
    }

private:
    static constexpr std::size_t kept = 4000;

    void run() override
    {
        while (! threadShouldExit())
        {
            juce::String path;
            {
                const juce::ScopedLock lock (guard);
                if (! waiting.empty())
                {
                    path = waiting.front();
                    waiting.pop_front();
                    reading = path;
                }
            }
            if (path.isEmpty())
            {
                wait (-1);
                continue;
            }
            auto wave = read (juce::File (path));
            {
                const juce::ScopedLock lock (guard);
                reading.clear();
                done[path] = std::move (wave);
                order.push_back (path);
                while (order.size() > kept)
                {
                    done.erase (order.front());
                    order.pop_front();
                }
            }
            triggerAsyncUpdate();
        }
    }

    std::shared_ptr<const RowWave> read (const juce::File& file)
    {
        auto wave = std::make_shared<RowWave>();
        if (! file.existsAsFile())
            return wave;
        const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples <= 0 || ! (reader->sampleRate > 0.0) || reader->numChannels == 0)
            return wave;
        const auto frames = reader->lengthInSamples;
        const auto channels = juce::jmin (2, (int) reader->numChannels);
        juce::AudioBuffer<float> block (channels, 2048);
        auto top = 0.0f;
        for (int i = 0; i < rowWaveColumns && ! threadShouldExit(); ++i)
        {
            const auto from = frames * i / rowWaveColumns;
            const auto count = (int) juce::jlimit<juce::int64> (1, block.getNumSamples(), frames * (i + 1) / rowWaveColumns - from);
            if (! reader->read (&block, 0, count, from, true, channels > 1))
                return wave;
            wave->peaks[(std::size_t) i] = block.getMagnitude (0, count);
            top = juce::jmax (top, wave->peaks[(std::size_t) i]);
        }
        if (top > 1.0e-6f) // normalised: a quiet file's shape still shows
            for (auto& p : wave->peaks)
                p /= top;
        wave->seconds = (double) frames / reader->sampleRate;
        return wave;
    }

    void handleAsyncUpdate() override { onReady(); }

    std::function<void()> onReady;
    juce::AudioFormatManager formats;
    juce::CriticalSection guard;
    std::map<juce::String, std::shared_ptr<const RowWave>> done;
    std::deque<juce::String> order, waiting;
    juce::String reading;
};
} // namespace
