// The drawn themes' browser: tabs, search box, folder branches, the selected row, sample waveforms and the preview
// box (the mock-up's tab(), search(), branch(), sel(), wavelet() and preview()). Colours come from the theme's SkinData.
#include "ui/skin/Skin.h"

#include <cmath>

namespace lynx::skin
{
void Skin::paintBrowserTab (juce::Graphics& g, juce::Rectangle<float> r, const char* file, bool on, bool hovered) const
{
    g.setColour (colour (on ? col().acc : col().panel2).brighter (hovered && ! on ? 0.18f : 0.0f));
    g.fillRect (r);
    namedIcon (g, file, r.withSizeKeepingCentre (16.0f, 16.0f), on ? Surface::on : Surface::panel);
}

void Skin::paintSearchBox (juce::Graphics& g, juce::Rectangle<float> r, bool focused) const
{
    g.setColour (colour (col().field));
    g.fillRect (r);
    g.setColour (colour (focused ? col().acc : col().fline));
    g.drawRect (r, 1.0f);
    namedIcon (g, "zoom.svg", { r.getX() + 6.0f, r.getY() + 5.0f, 16.0f, 16.0f }, Surface::panel);
}

void Skin::paintBrowserBranch (juce::Graphics& g, float x, float y, bool open) const
{
    juce::Path p;
    if (open)
        p.addTriangle (x, y + 4.0f, x + 9.0f, y + 4.0f, x + 4.5f, y + 10.0f);
    else
        p.addTriangle (x + 2.0f, y + 2.0f, x + 2.0f, y + 11.0f, x + 8.0f, y + 6.5f);
    g.setColour (colour (open ? col().link : col().text2));
    g.fillPath (p);
}

// `peaks` 0..1, one column of a pixel each
void Skin::paintRowWave (juce::Graphics& g, float x, float centreY, const float* peaks, int count, juce::Colour c) const
{
    juce::RectangleList<float> columns;
    for (int i = 0; i < count; ++i)
    {
        const auto a = juce::jlimit (0.06f, 1.0f, peaks[i]) * 8.0f;
        columns.addWithoutMerging ({ x + (float) i, centreY - a, 1.0f, a * 1.8f });
    }
    g.setColour (c);
    g.fillRectList (columns);
}

void Skin::paintPreviewBox (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().gl));
    g.fillRect (r);
    g.setColour (colour (col().line));
    g.drawRect (r, 1.0f);
}

// the whole file's peaks as bars about the middle of `r`; the part between `from` and `to` (0..1) is the one heard
void Skin::paintPreviewWave (juce::Graphics& g, juce::Rectangle<float> r, const float* peaks, int count, float from, float to) const
{
    if (count <= 0 || r.getWidth() < 4.0f)
        return;
    const auto mid = r.getCentreY();
    for (float x = 0.0f; x + 2.0f <= r.getWidth(); x += 3.0f)
    {
        const auto first = juce::jlimit (0, count - 1, (int) (x / r.getWidth() * (float) count));
        const auto last = juce::jlimit (first + 1, count, (int) ((x + 3.0f) / r.getWidth() * (float) count) + 1);
        auto peak = 0.0f;
        for (auto i = first; i < last; ++i)
            peak = juce::jmax (peak, peaks[i]);
        const auto h = juce::jmax (1.0f, peak * r.getHeight() * 0.5f);
        const auto at = x / r.getWidth();
        g.setColour (to > from && at >= from && at <= to ? colour (col().text) : colour (col().glWave));
        g.fillRect (r.getX() + x, mid - h, 2.0f, h * 2.0f);
    }
    if (to > from)
    {
        g.setColour (colour (col().now));
        g.fillRect (r.getX() + r.getWidth() * to, r.getY(), 1.5f, r.getHeight());
    }
}
} // namespace lynx::skin
