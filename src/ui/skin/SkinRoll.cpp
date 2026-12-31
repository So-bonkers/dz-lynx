// The drawn themes' piano roll: rows, grid, notes, velocity markers, ruler and keys (the mock-up's piano()). Colours come
// from the theme's SkinData; a theme overrides what carries its own motif.
#include "ui/skin/Skin.h"

namespace lynx::skin
{
void Skin::paintNote (juce::Graphics& g, juce::Rectangle<float> r, float velocity, bool selected) const
{
    const auto soft = colour (col().note).interpolatedWith (juce::Colour (0xff8a5a34), juce::jlimit (0.0f, 1.0f, (1.0f - velocity) * 1.6f));
    g.setColour (selected ? colour (col().now) : soft);
    g.fillRect (r);
    g.setColour (juce::Colour (0xffffe3aa).withAlpha (0.7f));
    g.fillRect (r.withHeight (1.0f));
    g.setColour (selected ? juce::Colour (0xfffff3de) : colour (col().noteD));
    g.fillRect (r.withWidth (juce::jmin (3.0f, r.getWidth())));
}

void Skin::paintGhostNote (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().ghost));
    g.fillRect (r.withTrimmedTop (r.getHeight() * 0.28f).withTrimmedBottom (r.getHeight() * 0.28f));
}

void Skin::paintVelocity (juce::Graphics& g, float x, float bottom, float height, bool selected) const
{
    const auto top = bottom - height;
    g.setColour (colour (selected ? col().now : col().note));
    g.fillRect (x + 2.0f, top, 1.6f, height);
    paintVelocityHead (g, { x + 2.8f, top });
}

void Skin::paintVelocityHead (juce::Graphics& g, juce::Point<float> at) const
{
    g.fillEllipse (at.x - 3.2f, at.y - 3.2f, 6.4f, 6.4f);
}

void Skin::paintRollRuler (juce::Graphics& g, juce::Rectangle<int> r) const
{
    g.setColour (colour (col().rul));
    g.fillRect (r);
    g.setColour (colour (col().gl2));
    g.fillRect (r.withTop (r.getBottom() - 1));
}

void Skin::paintRollBar (juce::Graphics& g, float x, juce::Rectangle<int> ruler, const juce::String& number) const
{
    g.setColour (colour (col().pg3));
    g.fillRect (x, (float) ruler.getY(), 1.0f, (float) ruler.getHeight());
    text (g, number, x + 6.0f, (float) ruler.getBottom() - 5.0f, colour (col().rulT), { 12.5f, 600, Face::title });
}

void Skin::paintKey (juce::Graphics& g, juce::Rectangle<float> r, int key, bool lit, const juce::String& label) const
{
    const auto pitch = key % 12;
    const auto black = pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10;
    g.setColour (colour (col().kw));
    g.fillRect (r);
    if (black)
    {
        g.setColour (colour (col().kb));
        g.fillRect (r.withWidth (r.getWidth() * 0.62f));
        g.setColour (colour (col().kl));
        g.fillRect (r.getX() + r.getWidth() * 0.62f, r.getCentreY(), r.getWidth() * 0.38f, 1.0f);
    }
    else if (pitch == 0 || pitch == 5) // (B/C and E/F: the only white keys that touch)
    {
        g.setColour (colour (col().kl));
        g.fillRect (r.getX(), r.getBottom() - 0.5f, r.getWidth(), 1.0f);
    }
    if (lit)
    {
        g.setColour (colour (col().now));
        g.fillRect (r);
    }
    if (label.isNotEmpty())
        text (g, label, r.getRight() - 4.0f, r.getBottom() - 1.5f, colour (lit ? col().onMute : col().kt),
              { juce::jmin (11.0f, r.getHeight() + 1.0f), 600, Face::ui, Align::right });
}
} // namespace lynx::skin
