// Ajrakh: block-printed cloth from Kutch. Indigo and madder grounds, white resist lines and dots, eight-fold stars.
// A port of mockups-v2/src/skin-3-ajrakh.js: each function here is one of its methods.
#include "ui/I18n.h"
#include "ui/skin/Skin.h"

#include <cmath>
#include <map>

#include <LynxSkinData.h>

namespace lynx::skin
{
namespace
{
juce::Point<float> polar (juce::Point<float> c, float r, float degrees)
{
    const auto a = juce::degreesToRadians (degrees);
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

// the eight-fold star every printed motif is built from
juce::Path star (float cx, float cy, float r, float rotation = 0.0f, float inner = 0.72f)
{
    juce::Path p;
    for (int i = 0; i < 16; ++i)
    {
        const auto pt = polar ({ cx, cy }, i % 2 ? r * inner : r, rotation + (float) i * 22.5f);
        if (i == 0)
            p.startNewSubPath (pt);
        else
            p.lineTo (pt);
    }
    p.closeSubPath();
    return p;
}

void dot (juce::Graphics& g, juce::Point<float> at, float r) { g.fillEllipse (at.x - r, at.y - r, 2.0f * r, 2.0f * r); }

float knobDegrees (float v) { return -135.0f + 270.0f * v; }

class AjrakhSkin final : public Skin
{
public:
    using Skin::Skin;

    juce::Typeface::Ptr typeface (Face face, int weight) const override
    {
        auto& slot = faces[(face == Face::title ? 3 : 0) + (weight >= 700 ? 2 : weight >= 600 ? 1 : 0)];
        if (slot == nullptr)
        {
            const auto title = face == Face::title;
            const auto* data = title ? (weight >= 700 ? lynxskindata::EczarBold_ttf : weight >= 600 ? lynxskindata::EczarSemiBold_ttf : lynxskindata::EczarMedium_ttf)
                                     : (weight >= 700 ? lynxskindata::HindBold_ttf : weight >= 600 ? lynxskindata::HindSemiBold_ttf : lynxskindata::HindMedium_ttf);
            const auto size = title ? (weight >= 700 ? lynxskindata::EczarBold_ttfSize : weight >= 600 ? lynxskindata::EczarSemiBold_ttfSize : lynxskindata::EczarMedium_ttfSize)
                                    : (weight >= 700 ? lynxskindata::HindBold_ttfSize : weight >= 600 ? lynxskindata::HindSemiBold_ttfSize : lynxskindata::HindMedium_ttfSize);
            slot = juce::Typeface::createSystemTypefaceFor (data, (std::size_t) size);
        }
        return slot;
    }

    // the printed ground: a 24 px tile of outlined stars and resist dots
    void paintGround (juce::Graphics& g, juce::Rectangle<int> area) const override
    {
        paintTiled (g, area, 0, 24, 24, [this] (juce::Graphics& t) {
            t.fillAll (colour (col().bg));
            t.setColour (juce::Colour (0xff2b427c));
            t.strokePath (star (12.0f, 12.0f, 6.4f), juce::PathStrokeType (1.0f));
            t.setColour (colour (col().head));
            dot (t, { 12.0f, 12.0f }, 1.8f);
            t.setColour (juce::Colour (0xff3a5394));
            for (const auto x : { 0.0f, 24.0f })
                for (const auto y : { 0.0f, 24.0f })
                    dot (t, { x, y }, 1.6f);
            for (const auto p : { juce::Point<float> (12, 0), juce::Point<float> (0, 12), juce::Point<float> (12, 24), juce::Point<float> (24, 12) })
                dot (t, p, 0.9f);
        });
    }

    void paintClipMark (juce::Graphics& g, juce::Point<float> at, juce::Colour ink) const override
    {
        g.setColour (ink);
        g.fillPath (star (at.x, at.y, 4.2f));
    }

    void paintRackMotif (juce::Graphics& g, juce::Point<float> at, juce::Colour ink) const override
    {
        g.setColour (ink);
        g.fillPath (star (at.x, at.y, 5.6f));
    }

    void paintRackLamp (juce::Graphics& g, juce::Point<float> at, bool on) const override
    {
        const auto shape = star (at.x, at.y, 5.4f);
        g.setColour (colour (on ? col().led : col().ledOff));
        g.fillPath (shape);
        g.setColour (colour (col().field));
        g.strokePath (shape, juce::PathStrokeType (1.0f));
        if (on)
        {
            g.setColour (juce::Colour (0xffb5491c));
            dot (g, at, 1.6f);
        }
    }

    // a lit step is a printed block: a star in a star. Pale channels (the kit) print in blue, the others in madder
    void paintRackStep (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour channel, bool on, bool secondGroup) const override
    {
        const auto c = r.getCentre();
        if (on)
        {
            const auto pale = channel.getPerceivedBrightness() > 0.82f;
            const auto q = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
            g.setColour (colour (col().text));
            g.fillRect (r);
            g.setColour (pale ? juce::Colour (0xff1a2c5c) : colour (col().head));
            g.fillPath (star (c.x, c.y, q - 1.2f));
            g.setColour (colour (pale ? col().acc : col().text));
            g.fillPath (star (c.x, c.y, q * 0.4f));
            return;
        }
        g.setColour (colour (secondGroup ? col().step2 : col().step1));
        g.fillRect (r);
        g.setColour (juce::Colour (secondGroup ? 0xffa0566a : 0xff5f7cc0));
        dot (g, c, 1.6f);
    }

    void paintVelocityHead (juce::Graphics& g, juce::Point<float> at) const override { g.fillPath (star (at.x, at.y, 4.2f)); }

    // the printed border band under the top bar: 18 px high, a motif every 28 px
    void paintBand (juce::Graphics& g, juce::Rectangle<int> area) const
    {
        paintTiled (g, area, 1, 28, 18, [this] (juce::Graphics& t) {
            const auto cream = colour (col().text), ground = colour (col().bg);
            t.fillAll (colour (col().head));
            t.setColour (cream);
            t.fillRect (0, 0, 28, 1);
            t.fillRect (0, 17, 28, 1);
            auto s = star (14.0f, 9.0f, 6.6f);
            t.setColour (ground);
            t.fillPath (s);
            t.setColour (cream);
            t.strokePath (s, juce::PathStrokeType (1.0f));
            t.setColour (colour (col().acc));
            t.fillPath (star (14.0f, 9.0f, 3.0f));
            // half diamonds at the tile's two sides: filled closed (JUCE does not close an open path when it fills), stroked
            // open, so no line runs down the tile's edge
            juce::Path fill, outline;
            for (const auto x : { 0.0f, 28.0f })
            {
                const auto tip = x == 0.0f ? 3.4f : 24.6f;
                fill.addTriangle (x, 3.4f, tip, 9.0f, x, 14.6f);
                outline.startNewSubPath (x, 3.4f);
                outline.lineTo (tip, 9.0f);
                outline.lineTo (x, 14.6f);
            }
            t.setColour (ground);
            t.fillPath (fill);
            t.setColour (cream);
            t.strokePath (outline, juce::PathStrokeType (0.9f));
            for (const auto x : { 5.6f, 22.4f })
                for (const auto y : { 4.2f, 13.8f })
                    dot (t, { x, y }, 0.9f);
        });
    }

    void paintGenerateButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& subtitle) const override
    {
        const auto x = r.getX(), y = r.getY(), w = r.getWidth();
        g.setColour (colour (col().acc));
        g.fillRect (r);
        g.setColour (colour (col().head));
        g.drawRect (juce::Rectangle<float> (x + 2.0f, y + 2.0f, w - 4.0f, 50.0f), 1.0f);
        g.fillPath (star (x + 34.0f, y + 27.0f, 21.0f));
        const auto inner = star (x + 34.0f, y + 27.0f, 15.0f);
        g.setColour (colour (col().bg));
        g.fillPath (inner);
        g.setColour (colour (col().text));
        g.strokePath (inner, juce::PathStrokeType (1.0f));
        paintLogo (g, { x + 27.0f, y + 20.0f }, 13.0f, colour (col().text), colour (col().now));

        TextStyle name;
        name.px = 21.0f;
        name.weight = 700;
        name.face = Face::title;
        text (g, tr ("Generate music"), x + 66.0f, y + 24.0f, juce::Colour (0xff1a1206), name);
        TextStyle detail;
        detail.px = 13.5f;
        detail.weight = 600;
        detail.maxWidth = w - 100.0f;
        text (g, subtitle, x + 66.0f, y + 43.0f, juce::Colour (0xff3b2307), detail);

        juce::Path caret;
        caret.addTriangle (x + w - 28.0f, y + 24.0f, x + w - 16.0f, y + 24.0f, x + w - 22.0f, y + 31.0f);
        g.setColour (juce::Colour (0xff1a1206));
        g.fillPath (caret);
    }

    // madder with a row of resist dots under it, as the mock-up's hbar()
    void paintHeader (juce::Graphics& g, juce::Rectangle<int> bar, bool focused) const override
    {
        g.setColour (colour (col().head));
        g.fillRect (bar);
        const auto strip = bar.toFloat().removeFromBottom (5.0f);
        g.setColour (juce::Colour (0xff0a1229));
        g.fillRect (strip);
        // (the focused panel's dots are amber: the keys go there)
        g.setColour (colour (focused ? col().acc : col().text));
        juce::Path dots;
        const auto clip = g.getClipBounds().toFloat();
        for (auto x = (float) bar.getX() + 7.0f; x + 3.0f <= (float) bar.getRight() - 4.0f; x += 6.0f)
            if (x + 2.0f >= clip.getX() && x - 2.0f <= clip.getRight())
                dots.addEllipse (x - 1.05f, strip.getY() + 2.5f - 1.05f, 2.1f, 2.1f);
        g.fillPath (dots);
    }

    void paintPlate (juce::Graphics& g, juce::Rectangle<float> r) const override
    {
        g.setColour (colour (col().bg));
        g.fillRect (r);
        g.setColour (juce::Colour (0xff8a94b4));
        g.drawRect (r, 1.0f);
    }

    // a double printed frame around the dark window
    void paintWindow (juce::Graphics& g, juce::Rectangle<float> r) const override
    {
        g.setColour (colour (col().text));
        g.fillRect (r.expanded (2.0f));
        g.setColour (colour (col().head));
        g.fillRect (r.expanded (1.0f));
        g.setColour (juce::Colour (0xff070d20));
        g.fillRect (r);
    }

    void paintTopBar (juce::Graphics& g, const TopBarLayout& l, int width) const override
    {
        g.setColour (colour (col().field));
        g.fillRect (0, 0, width, l.menuRow);
        paintGround (g, { 0, l.menuRow, width, l.height - l.menuRow });
        paintBand (g, { 0, l.height - 18, width, 18 });

        paintLogo (g, l.logo, l.logoSize, colour (col().text), colour (col().now));
        TextStyle name;
        name.px = 19.0f;
        name.weight = 600;
        name.face = Face::title;
        text (g, "DhunZilla", l.wordmark.x, l.wordmark.y, colour (col().text), name);

        for (const auto& plate : { l.modePlate, l.masterPlate, l.pitchPlate, l.meterPlate })
            if (! plate.isEmpty())
                paintPlate (g, plate.toFloat());
        for (const auto& window : { l.positionWindow, l.tempoWindow })
            if (! window.isEmpty())
                paintWindow (g, window.toFloat());
        g.setColour (colour (col().line2));
        g.fillRect (l.signature.getX() - 1, l.tempoWindow.getY() + 8, 1, 36);
        g.fillRect (l.key.getX() - 1, l.tempoWindow.getY() + 8, 1, 36);
    }

    // a printing block: madder disc, cream rim, a ring of dots and a star under the glyph
    void paintRoundButton (juce::Graphics& g, juce::Rectangle<float> bounds, Icon which, ButtonState state, bool big) const override
    {
        const auto c = bounds.getCentre();
        const auto r = bounds.getWidth() * 0.5f - 3.0f;
        juce::Graphics::ScopedSaveState saved (g);
        g.beginTransparencyLayer (state.enabled ? 1.0f : 0.5f);
        g.setColour (colour (col().field));
        dot (g, c, r + 2.5f);
        g.setColour (colour (state.hover ? col().link : col().text));
        dot (g, c, r + 1.0f);
        g.setColour (colour (state.on ? col().acc : col().head).darker (state.down ? 0.25f : 0.0f));
        dot (g, c, r - 0.6f);
        g.setColour (colour (state.on ? col().head : col().text));
        const auto dots = big ? 24 : 16;
        for (int i = 0; i < dots; ++i)
            dot (g, polar (c, r - 4.0f, (float) i * 360.0f / (float) dots), 1.0f);
        g.setColour (colour (state.on ? col().head : col().bg));
        g.fillPath (star (c.x, c.y, big ? r - 8.0f : r - 6.6f));
        const auto size = big ? 30.0f : 20.0f;
        const themes::SkinIconRoles glyph { col().headT, 0xffd39a8c, 0xffff7058, col().headT, col().led };
        icon (g, which, { c.x - size * 0.5f + (big ? 1.0f : 0.0f), c.y - size * 0.5f, size, size }, glyph);
        g.endTransparencyLayer();
    }

    // a star rosette inside a ring of dots; the lit dots and the pointer show the value
    void paintBrowserTab (juce::Graphics& g, juce::Rectangle<float> r, const char* file, bool on, bool hovered) const override
    {
        g.setColour ((on ? colour (col().acc) : juce::Colour (0xff22376d)).brighter (hovered && ! on ? 0.18f : 0.0f));
        g.fillRect (r);
        g.setColour (on ? colour (col().head) : juce::Colour (0xff0a1229));
        g.fillRect (r.withTop (r.getBottom() - 2.0f));
        namedIcon (g, file, { r.getCentreX() - 8.0f, r.getY() + 4.0f, 16.0f, 16.0f }, on ? Surface::on : Surface::panel);
    }

    void paintKnob (juce::Graphics& g, juce::Point<float> c, float r, float value, bool bipolar, bool enabled) const override
    {
        paintMixerKnob (g, c, r, value, bipolar, colour (col().led), enabled);
    }

    // `tint`: the lit dots (a send knob wears its return's colour)
    void paintMixerKnob (juce::Graphics& g, juce::Point<float> c, float r, float value, bool bipolar, juce::Colour tint,
                         bool enabled) const override
    {
        const auto n = r > 14.0f ? 17 : r > 9.0f ? 13 : 11;
        const auto q = r > 14.0f ? 1.9f : 1.25f;
        for (int i = 0; i < n; ++i)
        {
            const auto f = (float) i / (float) (n - 1);
            const auto lit = bipolar ? (value >= 0.5f ? f >= 0.5f && f <= value + 0.02f : f <= 0.5f && f >= value - 0.02f) : f <= value + 0.01f;
            g.setColour (lit && enabled ? tint : juce::Colour (0xff3d548f));
            dot (g, polar (c, r + 3.0f, knobDegrees (f)), q);
        }
        g.setColour (colour (col().text));
        dot (g, c, r);
        g.setColour (colour (col().head));
        dot (g, c, r - 1.1f);
        const auto angle = knobDegrees (value);
        if (r >= 7.5f)
        {
            const auto rosette = star (c.x, c.y, r - 2.0f, angle);
            g.setColour (colour (col().bg));
            g.fillPath (rosette);
            g.setColour (colour (col().text));
            g.strokePath (rosette, juce::PathStrokeType (r > 14.0f ? 1.1f : 0.8f));
            if (r > 14.0f)
            {
                const auto heart = star (c.x, c.y, r * 0.45f, angle);
                g.setColour (colour (col().head));
                g.fillPath (heart);
                g.setColour (colour (col().acc));
                g.strokePath (heart, juce::PathStrokeType (1.0f));
            }
        }
        g.setColour (colour (enabled ? col().led : col().dim));
        g.drawLine ({ polar (c, r * 0.15f, angle), polar (c, r - 0.6f, angle) }, r > 14.0f ? 3.0f : 2.0f);
    }

    // a teak printing block with a carved groove
    void paintStripFader (juce::Graphics& g, juce::Rectangle<float> r, float value, juce::Colour state, bool muted) const override
    {
        const auto cx = r.getCentreX();
        const juce::Rectangle<float> slot (cx - 2.0f, r.getY() - 3.0f, 4.0f, r.getHeight() + 6.0f);
        g.setColour (colour (col().slot));
        g.fillRoundedRectangle (slot, 2.0f);
        g.setColour (colour (col().line));
        g.drawRoundedRectangle (slot.reduced (0.5f), 2.0f, 1.0f);
        const auto y = r.getBottom() - value * r.getHeight();
        g.setColour (colour (col().line).withAlpha (0.6f));
        g.fillRect (cx - 11.0f, y - 6.0f, 22.0f, 16.0f);
        const juce::Rectangle<float> cap (cx - 11.0f, y - 9.0f, 22.0f, 16.0f);
        g.setColour (colour (col().cap));
        g.fillRect (cap);
        g.setColour (juce::Colour (0xff8d5c2b)); // the grain
        for (auto line = cap.getY() + 1.0f; line < cap.getBottom(); line += 3.0f)
            g.fillRect (cap.getX(), line, cap.getWidth(), 0.7f);
        g.setColour (juce::Colour (0xffdcae74));
        g.fillRect (cap.withHeight (1.4f));
        g.setColour (juce::Colour (0xff6d441c));
        g.fillRect (cap.getX(), y + 5.0f, cap.getWidth(), 2.0f);
        g.setColour (state.isTransparent() ? colour (col().capL) : state);
        g.fillRect (cx - 11.0f, y - 2.0f, 22.0f, 2.4f);
        g.setColour (juce::Colour (0xff6d441c));
        g.fillRect (cx - 3.0f, y - 7.0f, 6.0f, 4.0f);
        if (muted)
        {
            g.setColour (colour (col().panel).withAlpha (0.45f));
            g.fillRect (cap);
        }
    }

    // two columns of dots, like the resist dots of the print
    void paintStripMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, float peakHold, float warm, float zero, bool lit,
                          bool clipped, bool silenced) const override
    {
        const auto n = (int) (r.getHeight() / 4.4f);
        const auto q = juce::jmin (1.75f, r.getWidth() * 0.5f - 0.3f);
        const auto cx = r.getCentreX();
        const auto held = peakHold > 0.0f ? juce::jlimit (0, n - 1, (int) (peakHold * (float) n)) : -1;
        juce::Path low, mid, high;
        for (int i = 0; i < n; ++i)
        {
            const auto f = (float) i / (float) n;
            const auto on = f < level || i == held || (clipped && i == n - 1);
            if (lit && ! on)
                continue;
            const auto y = r.getBottom() - 2.0f - (float) i * 4.4f;
            auto& path = ! lit ? low : (clipped && i == n - 1) || f >= zero ? high : f >= warm ? mid : low;
            path.addEllipse (cx - q, y - q, 2.0f * q, 2.0f * q);
        }
        const auto fill = [&] (const juce::Path& path, std::uint32_t argb) {
            auto ink = colour (argb);
            if (lit && silenced)
                ink = ink.withMultipliedSaturation (0.55f).withMultipliedBrightness (0.62f);
            g.setColour (ink);
            g.fillPath (path);
        };
        fill (low, lit ? col().m1 : 0xff2a3f78);
        fill (mid, col().m2);
        fill (high, col().m3);
    }

private:
    // a repeating print, drawn once per display scale into an image and tiled
    template <typename Draw>
    void paintTiled (juce::Graphics& g, juce::Rectangle<int> area, int which, int w, int h, Draw&& draw) const
    {
        const auto scale = juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        auto& tile = tiles[{ which, juce::roundToInt (scale * 100.0f) }];
        if (! tile.isValid())
        {
            tile = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) w * scale), juce::roundToInt ((float) h * scale), true,
                                juce::SoftwareImageType());
            juce::Graphics t (tile);
            t.addTransform (juce::AffineTransform::scale ((float) tile.getWidth() / (float) w, (float) tile.getHeight() / (float) h));
            draw (t);
        }
        juce::Graphics::ScopedSaveState saved (g);
        if (! g.reduceClipRegion (area))
            return;
        // (the print is anchored at the window's origin, so two neighbouring areas continue one another)
        const auto x0 = area.getX() / w * w, y0 = which == 1 ? area.getY() : area.getY() / h * h;
        const auto clip = g.getClipBounds();
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        for (int y = y0; y < area.getBottom(); y += h)
            for (int x = x0; x < area.getRight(); x += w)
                if (clip.intersects (juce::Rectangle<int> (x, y, w, h)))
                    g.drawImageTransformed (tile, juce::AffineTransform::scale ((float) w / (float) tile.getWidth(), (float) h / (float) tile.getHeight())
                                                      .translated ((float) x, (float) y));
    }

    mutable juce::Typeface::Ptr faces[6];
    mutable std::map<std::pair<int, int>, juce::Image> tiles;
};
} // namespace

std::unique_ptr<Skin> makeAjrakhSkin (const themes::SkinData& data) { return std::make_unique<AjrakhSkin> (data); }
} // namespace lynx::skin
