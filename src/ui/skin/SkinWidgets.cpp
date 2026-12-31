// The widgets of a drawn theme's top bar: each one's paintSkinned() (ui/skin/SkinPart.h). Geometry from the mock-up's
// top() (mockups-v2/src/skin-3-ajrakh.js), relative to the widget's own bounds; colours from the theme's SkinData, shapes
// from the Skin's virtual functions.
#include "ui/HintBar.h"
#include "ui/I18n.h"
#include "ui/Toolbar.h"
#include "ui/skin/Skin.h"

namespace lynx::toolbar
{
namespace
{
using skin::Align;
using skin::Face;
using skin::Skin;
using skin::TextStyle;

TextStyle style (float px, int weight = 500, Align align = Align::left, Face face = Face::ui, float maxWidth = 0.0f, bool tabular = false)
{
    TextStyle s;
    s.px = px;
    s.weight = weight;
    s.align = align;
    s.face = face;
    s.maxWidth = maxWidth;
    s.tabular = tabular;
    return s;
}

// the big value of a read-out column (tempo, signature, key) over its caption
void column (juce::Graphics& g, const Skin& s, int width, const juce::String& value, const juce::String& caption)
{
    const auto cx = (float) width * 0.5f;
    s.text (g, value, cx, 26.0f, juce::Colour (s.col().headT), style (23.0f, 500, Align::centre, Face::title, (float) width - 2.0f));
    s.text (g, caption, cx, 44.0f, juce::Colour (s.col().text2), style (12.5f, 500, Align::centre, Face::ui, (float) width - 2.0f));
}
} // namespace

// "28.3.00": bar, beat, hundredths of the beat. In the clock modes the big number is the time and the small one the bar.
void TimeDisplay::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const auto musical = [this] {
        const auto beats = juce::StringArray::fromTokens (textFor (Mode::beats), ":", "");
        const auto steps = juce::StringArray::fromTokens (textFor (Mode::bars), ":", "");
        if (beats.size() != 3 || steps.size() != 3) // (a count-in: "REC IN 3")
            return textFor (Mode::beats);
        const auto perBeat = juce::jmax (1, 16 / juce::jmax (1, engine.getSong().beatUnit));
        const auto ticks = (beats[2].getIntValue() - 1) * 24 + steps[2].getIntValue(); // (FL's 24 ticks a step)
        return juce::String (beats[0].getIntValue()) + "." + juce::String (beats[1].getIntValue()) + "."
               + juce::String (juce::jlimit (0, 99, ticks * 100 / (perBeat * 24))).paddedLeft ('0', 2);
    };
    const auto clock = [this] {
        const auto t = textFor (mode == Mode::smpte ? Mode::smpte : Mode::clock);
        const auto last = t.lastIndexOfChar (':');
        return mode == Mode::smpte || last < 0 ? t : t.substring (0, last) + "." + t.substring (last + 1);
    };
    const auto timeFirst = mode == Mode::clock || mode == Mode::smpte;
    const auto big = timeFirst ? clock() : musical();
    const auto small = timeFirst ? musical() : clock();
    s.text (g, big, 14.0f, 38.0f, juce::Colour (s.col().headT), style (43.0f, 500, Align::left, Face::title, 190.0f, true));
    const auto right = (float) getWidth() - 10.0f;
    s.text (g, small, right, 22.0f, juce::Colour (s.col().led), style (18.0f, 500, Align::right, Face::title, 0.0f, true));
    s.text (g, skinLoopText(), right, 42.0f, juce::Colour (s.col().text2), style (13.0f, 500, Align::right));
}

juce::String TimeDisplay::skinLoopText() const
{
    const auto& song = engine.getSong();
    const auto bar = juce::jmax<std::int64_t> (1, song.barTicks());
    if (! song.hasLoop() || song.loopOff)
        return {};
    return tr ("loop") + " " + juce::String (song.loopStart / bar + 1) + juce::String::charToString (0x2013)
           + juce::String ((song.loopEnd - 1) / bar + 1);
}

void MasterKnob::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const auto range = spec();
    const auto v = value();
    const auto value01 = (float) ((v - range.minimum) / (range.maximum - range.minimum));
    s.paintKnob (g, { 26.0f, 27.0f }, 17.0f, value01, kind == Kind::pitch, available());
    const auto room = (float) getWidth() - 55.0f;
    s.text (g, kind == Kind::volume ? tr ("Master") : tr ("Pitch"), 53.0f, 23.0f, juce::Colour (s.col().text), style (13.5f, 600, Align::left, Face::ui, room));
    s.text (g, available() ? range.text (v) : tr ("no mixer"), 53.0f, 40.0f, juce::Colour (s.col().text2), style (13.0f, 500, Align::left, Face::ui, room));
}

void PerformanceMeter::setSkinOutput (const juce::String& outDb)
{
    if (outDb != skinOut)
    {
        skinOut = outDb;
        repaint();
    }
}

void PerformanceMeter::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const std::pair<juce::String, juce::String> readouts[] {
        { "CPU", juce::String (juce::roundToInt (cpuSmoothed * 100.0)) + "%" },
        { "RAM", memory >= (std::int64_t) 1 << 30 ? juce::String ((double) memory / (double) (1 << 30), 1) + " GB"
                                                  : juce::String (memory >> 20) + " MB" },
        { tr ("Voices"), juce::String (voices) },
        { tr ("Out"), skinOut }
    };
    float x = 0.0f;
    const auto baseline = 16.5f;
    for (const auto& [name, v] : readouts)
    {
        const auto caption = style (13.0f), number = style (13.0f, 600);
        const auto w1 = s.textWidth (name, caption), w2 = s.textWidth (v, number);
        if (x + w1 + 5.0f + w2 > (float) getWidth())
            break;
        s.text (g, name, x, baseline, juce::Colour (s.col().text2), caption);
        x += w1 + 5.0f;
        s.text (g, v, x, baseline, juce::Colour (s.col().text), number);
        x += w2 + 18.0f;
    }
}

float OutputMonitor::skinPeakDb() const noexcept { return juce::Decibels::gainToDecibels (juce::jmax (sidePeak[0], sidePeak[1]), -100.0f); }

void OutputMonitor::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const auto level = [this] (int side) { return Skin::meterPosition (juce::Decibels::gainToDecibels (sidePeak[(std::size_t) side], -100.0f)); };
    s.paintOutputMeter (g, getLocalBounds().toFloat(), level (0), level (1));
}

void KeyPanel::paintSkinned (juce::Graphics& g)
{
    const auto shortName = text.replace (" Major", " maj").replace (" Minor", " min").replace (" major", " maj").replace (" minor", " min");
    column (g, *skin::active(), getWidth(), shortName.isEmpty() ? juce::String::charToString (0x2013) : shortName, tr ("key"));
}

void SignatureBox::paintSkinned (juce::Graphics& g)
{
    column (g, *skin::active(), getWidth(), (shown.isEmpty() ? text() : shown).removeCharacters (" "), tr ("time"));
}
} // namespace lynx::toolbar

namespace lynx::ui
{
void HintBar::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    auto line = current.text;
    if (current.value.isNotEmpty())
        line << (line.isEmpty() ? "" : ": ") << current.value;
    line = line.replaceCharacter ('\n', ' ');

    // one clean line, as the mock-up's: a long hint's parts (two spaces apart) are shown while they fit whole; a first
    // part that is too long by itself ends at a word
    skin::TextStyle style;
    const auto room = (float) getWidth();
    auto rest = line;
    juce::String shown;
    while (rest.isNotEmpty())
    {
        const auto gap = rest.indexOf ("  ");
        const auto part = (gap < 0 ? rest : rest.substring (0, gap)).trim();
        const auto longer = shown.isEmpty() ? part : shown + "  " + part;
        if (s.textWidth (longer, style) > room)
            break;
        shown = longer;
        rest = gap < 0 ? juce::String() : rest.substring (gap).trimStart();
    }
    if (shown.isEmpty())
    {
        shown = line.upToFirstOccurrenceOf ("  ", false, false);
        // (first at a clause's end, else at a word's)
        for (const auto* mark : { " (", "; ", ": " })
            if (const auto cut = shown.lastIndexOf (mark); cut > 0 && s.textWidth (shown, style) > room)
                shown = shown.substring (0, cut);
        while (shown.containsChar (' ') && s.textWidth (shown, style) > room)
            shown = shown.upToLastOccurrenceOf (" ", false, false).trimCharactersAtEnd (" ,;:(");
        style.maxWidth = room; // (a single word wider than the room)
    }
    s.text (g, shown, 0.0f, (float) getHeight() * 0.5f + 4.5f, juce::Colour (s.col().text2), style);
}
} // namespace lynx::ui
