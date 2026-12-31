#include "ui/skin/Skin.h"

#include <cmath>
#include <map>

#include <LynxSkinData.h>

#include "ui/I18n.h"
#include "ui/Theme.h"

namespace lynx::skin
{
namespace
{
std::unique_ptr<Skin>& current()
{
    // never destroyed with the statics: its typefaces and drawables go when JUCE shuts down (DeletedAtShutdown below)
    static auto* skin = new std::unique_ptr<Skin>();
    return *skin;
}

struct Cleanup final : private juce::DeletedAtShutdown
{
    ~Cleanup() override { current().reset(); }
};

struct IconFile
{
    Icon icon;
    const char* file;
};
const IconFile iconFiles[] {
#include "ui/skin/SkinIcons.inc"
};

juce::String svgSource (const char* file)
{
    for (int i = 0; i < lynxskindata::namedResourceListSize; ++i)
        if (juce::String (lynxskindata::originalFilenames[i]) == file)
        {
            int size = 0;
            if (const auto* data = lynxskindata::getNamedResource (lynxskindata::namedResourceList[i], size))
                return juce::String::fromUTF8 (data, size);
        }
    return {};
}
} // namespace

struct Skin::IconCache
{
    struct Entry
    {
        std::unique_ptr<juce::Drawable> drawable;
        float size = 20.0f; // the drawing's own canvas
    };
    juce::CriticalSection lock;
    std::map<std::tuple<std::string, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>, Entry> entries;
};

Skin::Skin (const themes::SkinData& d) : skinData (d), icons (std::make_unique<IconCache>()) {}
Skin::~Skin() = default;

Skin* active() noexcept { return current().get(); }

void setActive (const std::string& id)
{
    auto& skin = current();
    const auto* data = themes::findSkin (id);
    const auto same = data == nullptr ? skin == nullptr : skin != nullptr && &skin->data() == data;
    if (same)
        return;
    skin.reset();
    if (data != nullptr)
    {
        static Cleanup* cleanup = new Cleanup();
        juce::ignoreUnused (cleanup);
        skin = makeAjrakhSkin (*data); // (the next theme: pick its factory by data->id here)
    }
    theme::clearFontCache();
    juce::Typeface::clearTypefaceCache();
}

bool inPanelHeader (const juce::Component& c)
{
    for (auto* parent = c.getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
        if (parent->getProperties().contains (panelFrameProperty))
            return parent->getLocalArea (&c, c.getLocalBounds()).getCentreY() <= panelHeaderHeight;
    return false;
}

void applyColours()
{
    static const auto builtInKeyWhite = theme::colour::keyWhite;
    theme::colour::keyWhite = builtInKeyWhite;
    if (auto* s = active())
    {
        const auto& c = s->col();
        theme::colour::playhead = theme::playhead = Skin::colour (c.now); // orange / red: the playhead and recording only
        theme::colour::keyWhite = Skin::colour (c.kw);
    }
}

// --- fonts -----------------------------------------------------------------------------------------
juce::Font Skin::font (float px, int weight, Face face) const
{
    return juce::Font (juce::FontOptions (typeface (face, weight)).withPointHeight (px));
}

namespace
{
float lineWidth (const juce::Font& f, const juce::String& s, bool tabular)
{
    if (! tabular)
        return juce::GlyphArrangement::getStringWidth (f, s);
    const auto cell = juce::GlyphArrangement::getStringWidth (f, "0");
    float w = 0.0f;
    for (auto c : s)
        w += juce::CharacterFunctions::isDigit (c) ? cell : juce::GlyphArrangement::getStringWidth (f, juce::String::charToString (c));
    return w;
}
} // namespace

float Skin::textWidth (const juce::String& s, const TextStyle& style) const
{
    return lineWidth (font (style.px, style.weight, style.face), s, style.tabular);
}

void Skin::text (juce::Graphics& g, const juce::String& s, float x, float baseline, juce::Colour c, const TextStyle& style) const
{
    const auto f = font (style.px, style.weight, style.face);
    auto shown = s;
    auto width = lineWidth (f, shown, style.tabular);
    if (style.maxWidth > 0.0f && width > style.maxWidth)
    {
        auto cut = s;
        do
        {
            cut = cut.dropLastCharacters (1).trimEnd();
            shown = cut + juce::String::charToString (0x2026);
            width = lineWidth (f, shown, style.tabular);
        } while (cut.length() > 1 && width > style.maxWidth);
    }
    if (style.align == Align::centre)
        x -= width * 0.5f;
    else if (style.align == Align::right)
        x -= width;

    g.setColour (c);
    juce::GlyphArrangement glyphs;
    if (! style.tabular)
        glyphs.addLineOfText (f, shown, x, baseline);
    else
    {
        const auto cell = juce::GlyphArrangement::getStringWidth (f, "0");
        for (auto ch : shown)
        {
            const auto one = juce::String::charToString (ch);
            const auto own = juce::GlyphArrangement::getStringWidth (f, one);
            const auto advance = juce::CharacterFunctions::isDigit (ch) ? cell : own;
            glyphs.addLineOfText (f, one, x + (advance - own) * 0.5f, baseline);
            x += advance;
        }
    }
    glyphs.draw (g);
}

// --- icons ---------------------------------------------------------------------------------------
bool Skin::icon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, const themes::SkinIconRoles& r) const
{
    for (const auto& f : iconFiles)
        if (f.icon == which)
            return fileIcon (g, f.file, area, r);
    return false;
}

bool Skin::namedIcon (juce::Graphics& g, const char* file, juce::Rectangle<float> area, Surface surface) const
{
    return fileIcon (g, file, area, surface == Surface::head ? skinData.head : surface == Surface::on ? skinData.on : skinData.panel);
}

bool Skin::fileIcon (juce::Graphics& g, const char* file, juce::Rectangle<float> area, const themes::SkinIconRoles& r) const
{
    if (area.isEmpty())
        return false;
    const juce::ScopedLock lock (icons->lock);
    const auto key = std::make_tuple (std::string (file), r.ink, r.soft, r.now, r.sound, r.mark);
    auto it = icons->entries.find (key);
    if (it == icons->entries.end())
    {
        IconCache::Entry entry;
        {
            auto svg = svgSource (file);
            // the set is drawn in the Kattha cabinet's role colours: each becomes the theme's
            const std::pair<const char*, std::uint32_t> roles[] { { "#eae4cf", r.ink }, { "#9b8162", r.soft }, { "#fe612a", r.now },
                                                                  { "#58f7c0", r.sound }, { "#f3d798", r.mark } };
            // (two passes through placeholders: a theme's colour may be another role's source colour)
            for (int i = 0; i < 5; ++i)
                svg = svg.replace (roles[i].first, "@role" + juce::String (i), true);
            for (int i = 0; i < 5; ++i)
                svg = svg.replace ("@role" + juce::String (i), "#" + juce::Colour (roles[i].second).toDisplayString (false));
            if (auto xml = juce::parseXML (svg))
            {
                const auto box = juce::StringArray::fromTokens (xml->getStringAttribute ("viewBox"), " ", "");
                if (box.size() == 4)
                    entry.size = juce::jmax (box[2].getFloatValue(), box[3].getFloatValue());
                entry.drawable = juce::Drawable::createFromSVG (*xml);
            }
        }
        it = icons->entries.emplace (key, std::move (entry)).first;
    }
    if (it->second.drawable == nullptr)
        return false;
    const auto side = juce::jmin (area.getWidth(), area.getHeight());
    auto box = area.withSizeKeepingCentre (side, side);
    if (std::abs (side - it->second.size) < 0.01f) // (at its own size: on whole pixels, as drawn)
        box.setPosition (std::round (box.getX()), std::round (box.getY()));
    it->second.drawable->draw (g, 1.0f, juce::AffineTransform::scale (side / it->second.size).translated (box.getX(), box.getY()));
    return true;
}

bool Skin::icon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, Surface surface) const
{
    return icon (g, which, area, surface == Surface::head ? skinData.head : surface == Surface::on ? skinData.on : skinData.panel);
}

bool Skin::tintedIcon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, juce::Colour c) const
{
    const auto rgb = c.getARGB() | 0xff000000u;
    const auto& k = col();
    juce::Graphics::ScopedSaveState state (g);
    g.beginTransparencyLayer (c.getFloatAlpha());
    bool drawn = false;
    if (rgb == k.text || rgb == k.text2 || rgb == k.btnT)
        drawn = icon (g, which, area, Surface::panel);
    else if (rgb == k.headT || rgb == k.headT2)
        drawn = icon (g, which, area, Surface::head);
    else if (rgb == k.onAcc)
        drawn = icon (g, which, area, Surface::on);
    else
        drawn = icon (g, which, area, themes::SkinIconRoles { rgb, rgb, rgb, rgb, rgb });
    g.endTransparencyLayer();
    return drawn;
}

// --- material: flat defaults -------------------------------------------------------------------------
void Skin::paintGround (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setColour (colour (col().bg));
    g.fillRect (area);
}

void Skin::paintLogo (juce::Graphics& g, juce::Point<float> at, float size, juce::Colour ink, juce::Colour mark) const
{
    // DhunZilla's Z with the needle for its stroke, on an 18 px grid
    const auto t = juce::AffineTransform::scale (size / 18.0f).translated (at.x, at.y);
    juce::Path bars, needle;
    bars.addRectangle (0.0f, 0.0f, 14.0f, 4.0f);
    bars.addRectangle (4.0f, 12.0f, 14.0f, 4.0f);
    needle.startNewSubPath (12.4f, 3.4f);
    needle.cubicTo (11.6f, 8.4f, 6.4f, 7.6f, 5.6f, 12.6f);
    g.setColour (ink);
    g.fillPath (bars, t);
    g.setColour (mark);
    g.strokePath (needle, juce::PathStrokeType (3.0f), t);
}

TopBarLayout Skin::topBarLayout (int width) const
{
    TopBarLayout l;
    l.height = 122;
    l.menuRow = 34;
    l.logo = { 14.0f, 8.0f };
    l.wordmark = { 42.0f, 23.0f };
    l.menuX = 160;

    // the menu row: the file buttons and the machine read-outs hang from the right edge
    const auto right = juce::jmax (width, 1280);
    const auto centre = juce::jmin (1040, right - 880);
    l.title = { centre, 4, 180, 28 }; // (drawn from its left edge, as the mock-up)
    l.hint = { 612, 5, juce::jmax (0, juce::jmin (l.title.getX(), width - 620) - 8 - 612), 26 };

    // the transport row, left to right as the mock-up's
    const auto round = [] (int cx, int r) { return juce::Rectangle<int> (cx - r - 3, 69 - r - 3, 2 * r + 6, 2 * r + 6); };
    l.toStart = round (36, 19);
    l.stop = round (82, 19);
    l.play = round (136, 29);
    l.record = round (190, 19);
    l.loop = round (236, 19);
    l.modePlate = { 270, 42, 84, 54 };
    l.patternMode = { 273, 45, 78, 24 };
    l.songMode = { 273, 69, 78, 24 };
    l.positionWindow = { 368, 44, 300, 50 };
    l.position = l.positionWindow;
    l.tempoWindow = { 684, 44, 200, 50 };
    l.tempo = { 684, 44, 56, 50 };
    l.signature = { 741, 44, 57, 50 };
    l.key = { 799, 44, 85, 50 };

    // What follows flows on: whatever does not fit beside the transport starts another row, so a narrow window
    // loses nothing.
    constexpr int left = 12, rowHeight = 60;
    int cx = 900, row = 0;
    auto place = [&] (int w) { // the left edge of a group `w` wide, on the row in `row`
        if (cx + w + 6 > width && cx > left)
        {
            cx = left;
            ++row;
        }
        const auto x = cx;
        cx += w + 12;
        return x;
    };

    // the file buttons and the machine read-outs hang from the right of the menu row, or flow with the rest
    constexpr int fileWidth = 620, menuEnd = 570;
    const auto fileOnMenuRow = width - fileWidth >= menuEnd;

    // the hint line, where the menu row has no room left for it
    const auto hintFlows = l.hint.getWidth() < 150;
    auto x = place (132 + 8 + 118);
    l.masterPlate = { x, 42 + row * rowHeight, 132, 54 };
    l.pitchPlate = { x + 140, 42 + row * rowHeight, 118, 54 };
    x = place (196);
    l.meterPlate = { x, 42 + row * rowHeight, 196, 54 };
    auto block = [] (std::array<juce::Rectangle<int>, 6>& cells, int at, int top) {
        for (int i = 0; i < 6; ++i)
            cells[(std::size_t) i] = { at + (i % 3) * 28, top + (i / 3) * 26, 26, 24 };
    };
    x = place (96 + 82);
    block (l.recordToggles, x, 44 + row * rowHeight);
    block (l.windowToggles, x + 96, 44 + row * rowHeight);
    x = place (340);
    // (at the right edge, as the mock-up's at 1920)
    l.generate = { juce::jmax (x, juce::jmin (1572, width - 346)), 42 + row * rowHeight, 340, 54 };
    cx = l.generate.getRight() + 12;

    if (hintFlows)
    {
        const auto hintX = place (300);
        l.hint = { hintX, 56 + row * rowHeight, 300, 26 };
    }

    auto fileLeft = width - fileWidth, fileTop = 4;
    if (! fileOnMenuRow)
    {
        fileLeft = place (fileWidth - 8) + 4;
        fileTop = 56 + row * rowHeight;
    }
    auto icon = [fileTop] (int at) { return juce::Rectangle<int> (at - 4, fileTop, 26, 26); };
    l.undo = icon (fileLeft);
    l.redo = icon (fileLeft + 28);
    l.save = icon (fileLeft + 56);
    l.exportAudio = icon (fileLeft + 84);
    l.search = icon (fileLeft + 112);
    l.settings = icon (fileLeft + 140);
    l.readouts = { fileLeft + 184, fileTop + 2, fileWidth - 188, 24 };
    l.height += row * rowHeight;

    return l;
}

void Skin::paintGenerateButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& subtitle) const
{
    g.setColour (colour (col().acc));
    g.fillRect (r);
    TextStyle name;
    name.px = 21.0f;
    name.weight = 700;
    name.face = Face::title;
    text (g, tr ("Generate music"), r.getX() + 66.0f, r.getY() + 24.0f, colour (col().onAcc), name);
    TextStyle detail;
    detail.px = 13.5f;
    detail.weight = 600;
    detail.maxWidth = r.getWidth() - 100.0f;
    text (g, subtitle, r.getX() + 66.0f, r.getY() + 43.0f, colour (col().onAcc), detail);
}

void Skin::paintHeader (juce::Graphics& g, juce::Rectangle<int> bar, bool) const
{
    g.setColour (colour (col().head));
    g.fillRect (bar);
}

void Skin::paintHeaderTool (juce::Graphics& g, juce::Rectangle<float> r, Icon which, ButtonState state) const
{
    const auto side = juce::jmin (22.0f, r.getWidth(), r.getHeight());
    const auto box = r.withSizeKeepingCentre (side, side);
    if (state.on || state.hover || state.down)
    {
        g.setColour (state.on ? colour (col().acc) : juce::Colours::white.withAlpha (0.14f));
        g.fillRect (box);
    }
    juce::Graphics::ScopedSaveState saved (g);
    g.beginTransparencyLayer (state.enabled ? 1.0f : 0.4f);
    icon (g, which, box.withSizeKeepingCentre (16.0f, 16.0f), state.on ? Surface::on : Surface::head);
    g.endTransparencyLayer();
}

void Skin::paintPlate (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().bg));
    g.fillRect (r);
    g.setColour (colour (col().line2));
    g.drawRect (r, 1.0f);
}

void Skin::paintWindow (juce::Graphics& g, juce::Rectangle<float> r) const
{
    g.setColour (colour (col().field));
    g.fillRect (r);
    g.setColour (colour (col().fline));
    g.drawRect (r, 1.0f);
}

void Skin::paintTopBar (juce::Graphics& g, const TopBarLayout& l, int width) const
{
    g.setColour (colour (col().panel));
    g.fillRect (0, 0, width, l.height);
    g.setColour (colour (col().field));
    g.fillRect (0, 0, width, l.menuRow);
}

void Skin::paintRoundButton (juce::Graphics& g, juce::Rectangle<float> r, Icon which, ButtonState state, bool big) const
{
    g.setColour (colour (state.on ? col().acc : state.hover ? col().selRow : col().btn));
    g.fillEllipse (r.reduced (2.0f));
    const auto size = big ? 30.0f : 20.0f;
    icon (g, which, r.withSizeKeepingCentre (size, size), state.on ? Surface::on : Surface::panel);
}

void Skin::paintModeButton (juce::Graphics& g, juce::Rectangle<float> r, Icon which, const juce::String& label, ButtonState state) const
{
    g.setColour (colour (state.on ? col().acc : state.hover ? col().selRow : col().panel2));
    g.fillRect (r);
    icon (g, which, { r.getX() + 4.0f, r.getY() + 4.0f, 16.0f, 16.0f }, state.on ? Surface::on : Surface::panel);
    TextStyle style;
    style.weight = 600;
    style.maxWidth = r.getWidth() - 27.0f;
    text (g, label, r.getX() + 25.0f, r.getY() + 16.5f, colour (state.on ? col().onAcc : col().text), style);
}

void Skin::paintToggle (juce::Graphics& g, juce::Rectangle<float> r, Icon which, ButtonState state) const
{
    g.setColour (colour (state.on ? col().acc : state.hover || state.down ? col().selRow : col().step1));
    g.fillRect (r);
    g.setColour (colour (state.on ? col().link : col().fline));
    g.drawRect (r, 1.0f);
    juce::Graphics::ScopedSaveState saved (g);
    g.beginTransparencyLayer (state.enabled ? 1.0f : 0.4f);
    icon (g, which, r.withSizeKeepingCentre (18.0f, 18.0f), state.on ? Surface::on : Surface::panel);
    g.endTransparencyLayer();
}

void Skin::paintKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float value, bool bipolar, bool enabled) const
{
    theme::drawKnob (g, juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), value, bipolar,
                     colour (enabled ? col().led : col().dim));
}

float Skin::meterPosition (float db) noexcept
{
    // the mock-up's scale: -48 | -24 | -12 | -6 | 0 at 0, 0.25, 0.45, 0.62, 0.86 of the width, +6 at its end
    const std::pair<float, float> points[] { { -48.0f, 0.0f }, { -24.0f, 0.25f }, { -12.0f, 0.45f }, { -6.0f, 0.62f }, { 0.0f, 0.86f }, { 6.0f, 1.0f } };
    if (db <= points[0].first)
        return 0.0f;
    for (std::size_t i = 1; i < std::size (points); ++i)
        if (db <= points[i].first)
            return juce::jmap (db, points[i - 1].first, points[i].first, points[i - 1].second, points[i].second);
    return 1.0f;
}

void Skin::paintOutputMeter (juce::Graphics& g, juce::Rectangle<float> r, float left, float right) const
{
    constexpr int dots = 30;
    for (int row = 0; row < 2; ++row)
    {
        const auto level = row == 0 ? left : right;
        for (int i = 0; i < dots; ++i)
        {
            const auto lit = (float) i < level * (float) dots;
            g.setColour (colour (! lit ? col().mbg : i > 25 ? col().m3 : i > 18 ? col().m2 : col().m1));
            g.fillEllipse (r.getX() + 10.0f + (float) i * 6.1f - 2.2f, r.getY() + 14.0f + (float) row * 12.0f - 2.2f, 4.4f, 4.4f);
        }
    }
    const std::pair<const char*, float> scale[] { { "-48", 0.0f }, { "-24", 0.25f }, { "-12", 0.45f }, { "-6", 0.62f }, { "0", 0.86f } };
    for (const auto& [label, p] : scale)
    {
        TextStyle style;
        style.px = 11.5f;
        style.align = p > 0.0f ? Align::centre : Align::left;
        const auto s = juce::String (label).replace ("-", juce::String::charToString (0x2212));
        text (g, s, r.getX() + 10.0f + p * 177.0f, r.getY() + 46.0f, colour (col().text2), style);
    }
}
} // namespace lynx::skin
