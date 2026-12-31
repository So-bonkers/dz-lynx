// The drawn themes' channel rack: rows, lamps, channel buttons, step cells (the mock-up's rack()). Colours come from the
// theme's SkinData; a theme overrides what carries its own motif.
#include "ui/skin/Skin.h"

namespace lynx::skin
{
void Skin::paintRackName (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour channel, const juce::String& name, bool selected, bool muted) const
{
    g.setColour (selected ? colour (col().acc) : colour (col().btn).interpolatedWith (colour (col().bline), 0.12f));
    g.fillRect (r);
    g.setColour (selected ? colour (col().led).brighter (0.2f) : colour (col().bline));
    g.fillRect (r.withHeight (1.0f));
    g.setColour (colour (col().field));
    g.fillRect (r.withTop (r.getBottom() - 1.0f));
    paintRackMotif (g, { r.getX() + 10.0f, r.getCentreY() }, selected ? colour (col().head) : channel.withMultipliedAlpha (muted ? 0.45f : 1.0f));
    text (g, name, r.getX() + 21.0f, r.getCentreY() + 4.6f, colour (selected ? col().onAcc : col().text).withAlpha (muted ? 0.55f : 1.0f),
          { 13.0f, 600, Face::ui, Align::left, r.getWidth() - 24.0f });
}

void Skin::paintRackMotif (juce::Graphics& g, juce::Point<float> at, juce::Colour ink) const
{
    g.setColour (ink);
    g.fillEllipse (at.x - 4.0f, at.y - 4.0f, 8.0f, 8.0f);
}

void Skin::paintRackLamp (juce::Graphics& g, juce::Point<float> at, bool on) const
{
    g.setColour (colour (on ? col().led : col().ledOff));
    g.fillEllipse (at.x - 4.5f, at.y - 4.5f, 9.0f, 9.0f);
}

void Skin::paintRackStep (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour, bool on, bool secondGroup) const
{
    if (on)
    {
        g.setColour (colour (col().text));
        g.fillRect (r);
        return;
    }
    g.setColour (colour (secondGroup ? col().step2 : col().step1));
    g.fillRect (r);
    g.setColour (colour (secondGroup ? col().step2 : col().step1).brighter (0.9f));
    g.fillEllipse (r.getCentreX() - 1.6f, r.getCentreY() - 1.6f, 3.2f, 3.2f);
}

// the beat numbers over the steps: dots between them, the playing step marked with the motif
void Skin::paintRackBeats (juce::Graphics& g, float x, float y, int steps, float stepWidth, float cellWidth, int playing) const
{
    for (int s = 0; s < steps; ++s)
    {
        const auto centre = x + (float) s * stepWidth + cellWidth * 0.5f;
        if (s == playing)
            paintRackMotif (g, { centre, y + 6.0f }, colour (col().now));
        else if (s % 4 == 0)
            text (g, juce::String (s / 4 + 1), centre, y + 10.0f, colour (col().text2), { 11.0f, 600, Face::ui, Align::centre });
        else
        {
            g.setColour (colour (col().dim));
            g.fillEllipse (centre - 1.2f, y + 4.8f, 2.4f, 2.4f);
        }
    }
}

// the box a channel's notes are drawn in, divided in quarters
void Skin::paintRackNotesBox (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().gl));
    g.fillRect (r);
    g.setColour (colour (col().line));
    g.drawRect (r, 1.0f);
    g.setColour (colour (col().gl2));
    for (int i = 1; i < 4; ++i)
        g.fillRect (r.getX() + (float) i * r.getWidth() / 4.0f, r.getY() + 1.0f, 1.0f, r.getHeight() - 2.0f);
}

void Skin::paintRackAddBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, bool hovered) const
{
    juce::Path outline, dashed;
    outline.addRectangle (r.reduced (0.5f));
    const float dash[] = { 3.0f, 3.0f };
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dash, 2);
    g.setColour (colour (hovered ? col().text : col().text2));
    g.fillPath (dashed);
    text (g, label, r.getX() + 8.0f, r.getCentreY() + 4.2f, colour (col().text), { 12.0f, 600, Face::ui, Align::left, r.getWidth() - 12.0f });
}
} // namespace lynx::skin
