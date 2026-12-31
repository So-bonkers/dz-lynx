// The drawn themes' mixer and effects rack: buttons, effect slots, graph boxes and strips (the mock-up's slot(),
// fxFoot(), eq() and strip()). Colours come from the theme's SkinData; a theme overrides what carries its own motif.
#include "ui/skin/Skin.h"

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
} // namespace lynx::skin
