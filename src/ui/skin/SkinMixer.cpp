// The drawn themes' mixer and effects rack: buttons, effect slots, graph boxes and strips (the mock-up's slot(),
// fxFoot(), eq() and strip()). Colours come from the theme's SkinData; a theme overrides what carries its own motif.
#include "ui/skin/Skin.h"

#include <cmath>

namespace lynx::skin
{
void Skin::paintButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, ButtonState state) const
{
    g.setColour (state.on ? colour (col().acc) : colour (col().btn).brighter (state.hover ? 0.18f : 0.0f));
    g.fillRect (r);
    g.setColour (colour (state.on ? col().acc : col().bline));
    g.drawRect (r, 1.0f);
    text (g, label, r.getCentreX(), r.getCentreY() + 4.4f, colour (state.on ? col().onAcc : col().btnT).withAlpha (state.enabled ? 1.0f : 0.5f),
          { 12.0f, 700, Face::ui, Align::centre, r.getWidth() - 8.0f });
}

void Skin::paintFxSlot (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& sub, bool on, bool selected,
                        bool hovered) const
{
    g.setColour (colour (selected ? col().selRow : col().panel2).brighter (hovered ? 0.1f : 0.0f));
    g.fillRect (r);
    g.setColour (colour (selected ? col().acc : col().line));
    g.drawRect (r, 1.0f);
    const auto x = r.getX() + 24.0f, width = r.getWidth() - 24.0f - 52.0f;
    text (g, name, x, r.getCentreY() - (sub.isEmpty() ? -4.4f : 2.0f), colour (on ? col().text : col().text2), { 12.5f, 600, Face::ui, Align::left, width });
    if (sub.isNotEmpty())
        text (g, sub, x, r.getCentreY() + 13.0f, colour (col().text2), { 11.5f, 500, Face::ui, Align::left, width });
}

void Skin::paintGraphBox (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().gl));
    g.fillRect (r);
    g.setColour (colour (col().gl2).withMultipliedAlpha (0.7f));
    for (int i = 1; i < 6; ++i)
        g.fillRect (r.getX() + (float) i * r.getWidth() / 6.0f, r.getY() + 1.0f, 1.0f, r.getHeight() - 2.0f);
    for (int i = 1; i < 4; ++i)
        g.fillRect (r.getX() + 1.0f, r.getY() + (float) i * r.getHeight() / 4.0f, r.getWidth() - 2.0f, 1.0f);
    g.setColour (colour (col().line));
    g.drawRect (r, 1.0f);
}

// --- mixer strips (the mock-up's strip(), plate(), fxLine(), fader(), scale(), vm() and ms()) ----------------------

float Skin::mixerStripWidth (int layout) const
{
    // (mixerlayout::Layout: Compact, Compact 2, Compact alt, Wide, Wide 2, Wide 3, Wide alt, Extra large)
    static constexpr float widths[] = { 58.0f, 66.0f, 58.0f, 118.0f, 108.0f, 132.0f, 118.0f, 160.0f };
    return widths[juce::jlimit (0, 7, layout)];
}

float Skin::mixerMasterWidth (int layout) const { return layout <= 2 ? 72.0f : mixerStripWidth (layout) + 14.0f; }

StripLayout Skin::mixerStripLayout (int x, int width, int height, StripKind kind, bool correlationBar) const
{
    StripLayout l;
    const auto w = width;
    const auto h = juce::jmax (mixerStripLeastHeight(), height - StripMetrics::bottomPad);
    l.strip = { x, 0, w, h };
    l.plate = { x + 1, 1, w - 2, 24 };
    l.input = { x + 4, 26, w - 8, 3 };

    // what a short strip drops, in order: the knob labels, the second effect line, the first, the read-outs
    const auto correlation = correlationBar ? 6 : 0;
    const auto full = 152 + 40 + correlation; // everything, with a 40 px fader
    auto missing = juce::jmax (0, full - h);
    const auto labels = missing == 0;
    missing -= 10;
    auto rows = missing > 16 ? 0 : missing > 0 ? 1 : 2;
    const auto readouts = missing <= 32;
    // a tall strip lists more effects (up to 8) once the fader is long enough
    if (h > 320)
        rows = juce::jmin (8, 2 + (h - 320) / StripMetrics::fxRow);

    auto y = 30;
    if (rows > 0)
    {
        l.fx = { x + 4, y, w - 8, rows * StripMetrics::fxRow };
        y += rows * StripMetrics::fxRow;
    }
    const auto knobY = (float) y + 14.0f;
    y += 14 + (labels ? 32 : 18);
    l.labelBaseline = labels ? (int) knobY + 20 : 0;

    const auto knobTop = (int) knobY - 12, knobHeight = labels ? 34 : 24;
    const auto fx = (float) x;
    if (kind == StripKind::sending)
    {
        l.panKnob = { fx + (float) w * 0.22f, knobY };
        l.sendAKnob = { fx + (float) w * 0.55f, knobY };
        l.sendBKnob = { fx + (float) w * 0.82f, knobY };
        const auto a = x + juce::roundToInt ((float) w * 0.385f), b = x + juce::roundToInt ((float) w * 0.685f);
        l.pan = { x + 1, knobTop, a - x - 1, knobHeight };
        l.sendA = { a, knobTop, b - a, knobHeight };
        l.sendB = { b, knobTop, x + w - 1 - b, knobHeight };
    }
    else
    {
        l.panKnob = { fx + (float) w * 0.5f, knobY };
        l.panRadius = 8.5f;
        l.pan = { x + w / 2 - 20, knobTop, 40, knobHeight };
    }

    const auto below = (readouts ? 23 : 0) + 21 + correlation; // read-outs and the buttons under the fader
    const auto faderHeight = juce::jmax (20, h - below - y);
    const auto master = kind == StripKind::master;
    const auto centre = x + (master ? 34 : juce::jmax (16, juce::roundToInt ((float) w * 0.3f)));
    l.fader = { centre - 12, y, 24, faderHeight };
    const auto meterWidth = master ? 22 : w > 90 ? 18 : 12;
    l.meter = { x + w - meterWidth - 7, y - 3, meterWidth, faderHeight + 6 };
    l.scaleLabels = master;
    if (w >= 66)
        l.scale = { x + w - meterWidth - (master ? 13 : 16), y, 4, faderHeight };
    if (correlationBar)
        l.correlation = { x + 6, y + faderHeight + 4, w - 12, 4 };

    if (readouts)
    {
        const auto top = h - 40;
        const auto split = w >= 66 ? w - 48 : w - 4;
        l.gain = { x + 4, top, split, 16 };
        if (w >= 66)
            l.peak = { x + 4 + split, top, w - 6 - split, 16 };
    }

    const auto bw = (float) (w - 16) / 3.0f;
    const auto button = [&] (int q) {
        const auto left = (float) x + 6.0f + (float) q * (bw + 2.0f);
        return juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (left), h - 21, juce::roundToInt (left + bw), h - 5);
    };
    l.mute = button (0);
    l.solo = button (1);
    l.arm = button (2);
    return l;
}

void Skin::paintStrip (juce::Graphics& g, const StripLayout& l, bool selected, bool inSelection, bool hovered) const
{
    g.setColour (colour (selected ? col().selRow : col().panel).brighter (hovered && ! selected ? 0.05f : 0.0f));
    g.fillRect (l.strip);
    g.setColour (colour (selected || inSelection ? col().acc : col().line));
    g.drawRect (l.strip, 1);
}

void Skin::paintStripPlate (juce::Graphics& g, const StripLayout& l, juce::Colour track, const juce::String& number, const juce::String& name,
                            bool selected, bool muted, int numberInset) const
{
    const auto p = l.plate.toFloat();
    g.setColour (colour (selected ? col().acc : col().panel2));
    g.fillRect (p);
    g.setColour (track);
    g.fillRect (p.withHeight (3.0f));
    const auto x = (float) l.strip.getX(), w = (float) l.strip.getWidth();
    const TextStyle numberStyle { 11.5f, 700 };
    text (g, number, x + 6.0f + (float) numberInset, 18.0f, colour (selected ? col().onAcc : col().text2), numberStyle);
    const auto room = w - 14.0f - (float) numberInset - textWidth (number, numberStyle);
    if (room > 8.0f)
        text (g, name, x + w - 5.0f, 18.0f, colour (selected ? col().onAcc : col().text).withMultipliedAlpha (muted ? 0.55f : 1.0f),
              { 12.0f, 700, Face::ui, Align::right, room });
}

void Skin::paintStripFx (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& emptyText, bool playing,
                         bool hovered) const
{
    const auto box = r.withHeight (14.0f);
    g.setColour (colour (col().field).brighter (hovered ? 0.2f : 0.0f));
    g.fillRect (box);
    const TextStyle style { 10.8f, 500, Face::ui, Align::left, box.getWidth() - 14.0f };
    if (name.isEmpty())
    {
        text (g, emptyText, box.getX() + 12.0f, box.getY() + 11.0f, colour (col().text2), style);
        return;
    }
    g.setColour (colour (playing ? col().led : col().ledOff));
    g.fillEllipse (box.getX() + 6.0f - 2.2f, box.getY() + 7.0f - 2.2f, 4.4f, 4.4f);
    text (g, name, box.getX() + 12.0f, box.getY() + 11.0f, colour (col().text).withMultipliedAlpha (playing ? 1.0f : 0.55f), style);
}

juce::Colour Skin::mixerSendTint (int which) const { return juce::Colour (data().tracks[(std::size_t) (which == 0 ? 6 : 5)]); }

void Skin::paintMixerKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float value, bool bipolar, juce::Colour, bool enabled) const
{
    paintKnob (g, centre, radius, value, bipolar, enabled);
}

void Skin::paintStripFader (juce::Graphics& g, juce::Rectangle<float> r, float value, juce::Colour state, bool muted) const
{
    const auto cx = r.getCentreX();
    const juce::Rectangle<float> slot (cx - 2.0f, r.getY() - 3.0f, 4.0f, r.getHeight() + 6.0f);
    g.setColour (colour (col().slot));
    g.fillRoundedRectangle (slot, 2.0f);
    g.setColour (colour (col().line));
    g.drawRoundedRectangle (slot.reduced (0.5f), 2.0f, 1.0f);
    const auto y = r.getBottom() - value * r.getHeight();
    const juce::Rectangle<float> cap (cx - 10.0f, y - 7.0f, 20.0f, 14.0f);
    g.setColour (colour (col().cap).withMultipliedAlpha (muted ? 0.6f : 1.0f));
    g.fillRoundedRectangle (cap, 2.0f);
    g.setColour (state.isTransparent() ? colour (col().capL) : state);
    g.fillRect (cx - 10.0f, y - 0.75f, 20.0f, 1.5f);
}

void Skin::paintStripScale (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<std::pair<float, juce::String>>& marks, bool labels) const
{
    for (const auto& [at, label] : marks)
    {
        const auto y = std::round (r.getBottom() - at * r.getHeight());
        g.setColour (colour (col().text2));
        g.fillRect (r.getX(), y, 4.0f, 1.0f);
        if (labels)
            text (g, label, r.getX() - 3.0f, y + 3.8f, colour (col().text2), { 10.5f, 600, Face::ui, Align::right });
    }
}

void Skin::paintStripMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, float peakHold, float warm, float zero, bool lit,
                            bool clipped, bool silenced) const
{
    const auto n = (int) (r.getHeight() / 3.0f);
    const auto width = juce::jmax (1.0f, r.getWidth() - 1.0f);
    const auto held = peakHold > 0.0f ? juce::jlimit (0, n - 1, (int) (peakHold * (float) n)) : -1;
    for (int i = 0; i < n; ++i)
    {
        const auto f = (float) i / (float) n;
        const auto on = f < level || i == held || (clipped && i == n - 1);
        if (lit && ! on)
            continue;
        auto ink = colour (! lit ? col().mbg : (clipped && i == n - 1) || f >= zero ? col().m3 : f >= warm ? col().m2 : col().m1);
        if (lit && silenced)
            ink = ink.withMultipliedSaturation (0.55f).withMultipliedBrightness (0.62f);
        g.setColour (ink);
        g.fillRect (r.getX(), r.getBottom() - (float) (i + 1) * 3.0f, width, 2.0f);
    }
}

void Skin::paintStripButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& letter, bool on, juce::Colour lamp, bool hovered,
                             bool enabled) const
{
    const auto litFill = on && letter.isNotEmpty();
    g.setColour (litFill ? lamp : colour (col().btn).brighter (hovered && enabled ? 0.18f : 0.0f));
    g.fillRect (r);
    g.setColour (litFill ? lamp : colour (col().bline));
    g.drawRect (r, 1.0f);
    const auto alpha = enabled ? 1.0f : 0.35f;
    if (letter.isEmpty())
    {
        g.setColour ((on ? lamp : colour (col().text2)).withMultipliedAlpha (alpha));
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (r.getCentre()));
        return;
    }
    text (g, letter, r.getCentreX(), r.getCentreY() + 4.0f,
          (on ? colour (lamp == colour (col().acc) ? col().onAcc : col().onMute) : colour (col().btnT)).withMultipliedAlpha (alpha),
          { 11.0f, 700, Face::ui, Align::centre });
}
} // namespace lynx::skin
