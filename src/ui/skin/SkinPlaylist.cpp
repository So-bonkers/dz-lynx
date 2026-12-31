// The drawn themes' playlist: clips, lanes, ruler and track headers (the mock-up's playlist() and clip()). Colours come from
// the theme's SkinData; a theme overrides what carries its own motif.
#include "ui/skin/Skin.h"

namespace lynx::skin
{
namespace
{
constexpr float nameStrip = 13.0f;   // the clip's name band
constexpr float nameStripFrom = 26.0f; // shorter clips have none
constexpr float clipTowardsGround = 0.62f;

// dark or white ink, whichever reads on `c`
juce::Colour inkOn (juce::Colour c)
{
    const auto lum = 0.299f * c.getFloatRed() + 0.587f * c.getFloatGreen() + 0.114f * c.getFloatBlue();
    return lum > 0.55f ? juce::Colour (0xff14110f) : juce::Colours::white;
}
} // namespace

juce::Rectangle<float> Skin::paintClip (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool muted) const
{
    const auto ground = colour (col().gl);
    g.setColour (c.interpolatedWith (ground, muted ? 0.8f : clipTowardsGround));
    g.fillRect (r);
    if (r.getWidth() < 8.0f) // (zoomed far out: a plain bar)
        return r;
    const auto strip = r.getHeight() >= nameStripFrom;
    if (strip)
    {
        g.setColour (muted ? c.interpolatedWith (ground, 0.6f) : c);
        g.fillRect (r.withHeight (nameStrip));
    }
    g.setColour (c.interpolatedWith (ground, 0.25f));
    g.drawRect (r, 1.0f);
    return r.withTrimmedTop (strip ? nameStrip : 3.0f);
}

void Skin::paintClipName (juce::Graphics& g, juce::Rectangle<float> strip, float clipWidth, juce::Colour c, const juce::String& name, bool muted) const
{
    if (strip.getHeight() < 9.0f || clipWidth < 14.0f)
        return;
    const auto ink = muted ? colour (col().text) : inkOn (c);
    if (name.isNotEmpty())
        text (g, name, strip.getX() + 5.0f, strip.getY() + 10.8f, ink, { 11.0f, 600, Face::ui, Align::left, juce::jmax (1.0f, strip.getWidth() - 8.0f) });
    if (! muted && clipWidth > 40.0f)
        paintClipMark (g, { strip.getRight() - 8.0f, strip.getY() + 6.6f }, ink.withAlpha (0.55f));
}

juce::Colour Skin::clipInk (juce::Colour c, bool muted) const
{
    return muted ? c.interpolatedWith (colour (col().gl), 0.4f) : c.interpolatedWith (colour (col().text), 0.25f);
}

void Skin::clipToWaveColumns (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto bounds = area.getSmallestIntegerContainer().getIntersection (g.getClipBounds());
    juce::RectangleList<int> bars; // 2 px bars, 1 px apart, fixed to the clip's left edge
    const auto origin = juce::roundToInt (area.getX());
    for (auto x = origin + 3 * ((bounds.getX() - origin) / 3); x < bounds.getRight(); x += 3)
        bars.addWithoutMerging ({ x, bounds.getY(), 2, bounds.getHeight() });
    g.reduceClipRegion (bars);
}

void Skin::paintClipSelected (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().text));
    g.drawRect (r, 1.5f);
}

void Skin::paintLane (juce::Graphics& g, juce::Rectangle<int> r, int row) const
{
    g.setColour (colour (row % 2 != 0 ? col().gl1 : col().gl));
    g.fillRect (r);
    g.setColour (colour (col().gl2));
    g.fillRect (r.withTop (r.getBottom() - 1));
}

juce::Colour Skin::gridLine (int barNumber) const
{
    return colour ((barNumber - 1) % 4 == 0 ? col().gl2 : col().gl1b);
}

void Skin::paintRulerGround (juce::Graphics& g, juce::Rectangle<int> r) const
{
    g.setColour (colour (col().rul));
    g.fillRect (r);
    g.setColour (colour (col().gl2));
    g.fillRect (r.withTop (r.getBottom() - 1));
}

// numbers above, the section boxes below (paintRulerSection): `height` is the room for the numbers and ticks
void Skin::paintRulerBar (juce::Graphics& g, float x, float height, int number, bool labelled) const
{
    const auto quad = (number - 1) % 4 == 0;
    g.setColour (colour (quad ? col().rulT2 : col().gl2));
    g.fillRect (x, height - (quad ? 9.0f : 4.0f), 1.0f, quad ? 9.0f : 4.0f);
    if (! labelled)
        return;
    const auto big = (number - 1) % 8 == 0;
    text (g, juce::String (number), x + 4.0f, height - 1.5f, colour (big ? col().rulT : col().rulT2),
          { big ? 13.0f : 11.5f, big ? 700 : 500, Face::title });
}

void Skin::paintRulerSection (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name) const
{
    g.setColour (colour (col().gl1));
    g.fillRect (r);
    g.setColour (colour (col().rulT2));
    g.fillRect (r.withWidth (1.0f));
    text (g, name, r.getX() + 6.0f, r.getBottom() - 2.0f, colour (col().rulT2), { 11.5f, 600, Face::ui, Align::left, juce::jmax (1.0f, r.getWidth() - 9.0f) });
}

void Skin::paintRulerLoop (juce::Graphics& g, float x0, float x1, float y, bool off) const
{
    g.setColour (colour (off ? col().dim : col().acc));
    g.fillRect (x0, y, x1 - x0, 3.0f);
    juce::Path ends;
    ends.addTriangle (x0, y + 3.0f, x0 + 6.0f, y + 3.0f, x0, y + 9.0f);
    ends.addTriangle (x1, y + 3.0f, x1 - 6.0f, y + 3.0f, x1, y + 9.0f);
    g.fillPath (ends);
}

void Skin::paintNeedleHead (juce::Graphics& g, float x, float y) const
{
    juce::Path head;
    head.startNewSubPath (x - 6.0f, y);
    head.lineTo (x + 6.0f, y);
    head.lineTo (x + 6.0f, y + 6.0f);
    head.lineTo (x, y + 12.0f);
    head.lineTo (x - 6.0f, y + 6.0f);
    head.closeSubPath();
    g.setColour (colour (col().now));
    g.fillPath (head);
}

void Skin::paintTrackPlate (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour track, bool selected, bool hovered) const
{
    auto plate = colour (selected ? col().selRow : col().panel);
    if (hovered && ! selected)
        plate = plate.interpolatedWith (colour (col().selRow), 0.45f);
    g.setColour (plate);
    g.fillRect (r);
    g.setColour (colour (col().line));
    g.fillRect (r.withTop (r.getBottom() - 1.0f));
    g.setColour (track);
    g.fillRect (r.withWidth (4.0f).withTrimmedBottom (1.0f));
}

void Skin::paintTrackButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& letter, bool on, bool isMute) const
{
    g.setColour (colour (on ? (isMute ? col().now : col().acc) : col().btn));
    g.fillRect (r);
    if (! on)
    {
        g.setColour (colour (col().bline));
        g.drawRect (r, 1.0f);
    }
    text (g, letter, r.getCentreX(), r.getCentreY() + 4.0f, colour (on ? (isMute ? col().onMute : col().onAcc) : col().text2),
          { 11.0f, 700, Face::ui, Align::centre });
}

void Skin::paintTrackName (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, bool muted) const
{
    text (g, name, r.getX(), r.getCentreY() + 4.8f, colour (muted ? col().text2 : col().text), { 13.5f, 600, Face::title, Align::left, r.getWidth() });
}

void Skin::paintTrackMeter (juce::Graphics& g, juce::Rectangle<float> r, float left, float right) const
{
    // two columns of dots, lit from the bottom (the mock-up's vm)
    const float level[2] = { left, right };
    const auto column = r.getWidth() * 0.5f;
    const auto radius = juce::jmin (1.75f, column * 0.5f - 0.3f);
    const auto count = (int) (r.getHeight() / 4.4f);
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < count; ++i)
        {
            const auto at = (float) i / (float) count;
            g.setColour (colour (at >= level[side] ? col().mbg : at > 0.86f ? col().m3 : at > 0.66f ? col().m2 : col().m1).brighter (at >= level[side] ? 0.35f : 0.0f));
            g.fillEllipse (r.getX() + column * ((float) side + 0.5f) - radius, r.getBottom() - 2.0f - (float) i * 4.4f - radius, 2.0f * radius,
                           2.0f * radius);
        }
}
} // namespace lynx::skin
