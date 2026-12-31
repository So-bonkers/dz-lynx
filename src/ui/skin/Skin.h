#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/ThemeSkin.h"
#include "ui/Icons.h"

// The drawing of DhunZilla's themes. LYNX's own look has no skin: active() is nullptr and every component paints as it
// always did. A drawn theme (core/ThemeSkin.h) has one Skin object: components that know about skins ask it how to draw
// and where to put things. Theme names never appear in the components: what differs between themes is a virtual function
// here (overridden in the theme's own file, e.g. AjrakhSkin.cpp) or a colour in the theme's SkinData.
//
// All sizes are the mock-up's CSS pixels; text() takes the mock-up's baseline, as its T() does.
namespace lynx::skin
{
enum class Face { ui, title };        // the text face and the title / number face
enum class Surface { panel, head, on }; // where an icon sits (the three icon colour tables of SkinData)
enum class Align { left, centre, right };

struct TextStyle
{
    float px = 13.0f;
    int weight = 500; // 500, 600, 700
    Face face = Face::ui;
    Align align = Align::left;
    float maxWidth = 0.0f; // > 0: cut with an ellipsis
    bool tabular = false;  // digits in cells of one width (a running position)
};

struct ButtonState
{
    bool on = false, hover = false, down = false, enabled = true;
};

// Where the top bar's parts go (window pixels). An empty rectangle: that part is left out at this width.
struct TopBarLayout
{
    int height = 0, menuRow = 0;
    juce::Point<float> logo, wordmark;
    float logoSize = 18.0f;
    int menuX = 0, menuItemGap = 19;
    juce::Rectangle<int> hint, title, readouts;
    juce::Rectangle<int> undo, redo, save, exportAudio, search, settings;
    juce::Rectangle<int> toStart, stop, play, record, loop; // the round transport buttons
    juce::Rectangle<int> modePlate, patternMode, songMode;
    juce::Rectangle<int> positionWindow, position;
    juce::Rectangle<int> tempoWindow, tempo, signature, key;
    juce::Rectangle<int> masterPlate, pitchPlate, meterPlate;
    // two blocks of 3 x 2 switches: metronome, count-in, typing / wait, loop record, step edit; then the windows
    std::array<juce::Rectangle<int>, 6> recordToggles, windowToggles;
    // LYNX's controls the mock-up has no place for (they sit where its Generate music button is)
    juce::Rectangle<int> generate; // "Generate music" (greyed until there is a generator)
};

// The channel rack's sizes under a drawn theme (the mock-up's rack())
struct RackMetrics
{
    int rowHeight = 21, stepWidth = 20;
    int muteWidth = 26, knobWidth = 25, routeWidth = 28, selectWidth = 2, nameWidth = 104;
    int top = 16, foot = 18; // the beat numbers above the rows; the add-channel line under them
};

// --- mixer strips -------------------------------------------------------------------------------
// What a strip holds: the Master (scale labels, "Balance"), an insert with two send knobs (the return inserts), or an
// insert with its pan only (a return itself, a song without returns, a narrow layout)
enum class StripKind { master, sending, plain };

// Where a strip's parts go, relative to the strips component. Drawing, mouse hit areas and accessibility all read this.
// An empty rectangle: that part is left out at this size.
struct StripLayout
{
    juce::Rectangle<int> strip, plate, input, fx, pan, sendA, sendB, fader, meter, scale, gain, peak, correlation, mute, solo, arm;
    juce::Point<float> panKnob, sendAKnob, sendBKnob;
    float panRadius = 8.0f, sendRadius = 6.5f;
    int labelBaseline = 0; // under the knobs (0: left out)
    bool scaleLabels = false;
};

// Fixed sizes of a strip
struct StripMetrics
{
    static constexpr int fxRow = 16;   // one effect line
    static constexpr int bottomPad = 3;
};

class Skin
{
public:
    explicit Skin (const themes::SkinData& data);
    virtual ~Skin();

    const themes::SkinData& data() const noexcept { return skinData; }
    const themes::SkinColours& col() const noexcept { return skinData.c; }
    static juce::Colour colour (std::uint32_t argb) { return juce::Colour (argb); }

    // --- fonts --------------------------------------------------------------------------------
    virtual juce::Typeface::Ptr typeface (Face face, int weight) const = 0;
    juce::Font font (float px, int weight = 500, Face face = Face::ui) const;
    float textWidth (const juce::String& s, const TextStyle& style) const;
    void text (juce::Graphics& g, const juce::String& s, float x, float baseline, juce::Colour colour, const TextStyle& style) const;

    // --- icons ----------------------------------------------------------------------------------
    // The icon in the surface's colour roles, fitted into `area`. False: the set has no such icon.
    bool icon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, Surface surface) const;
    bool icon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, const themes::SkinIconRoles& roles) const;
    // a drawing of the set that no LYNX icon stands for (a file of resources/skin/icons)
    bool namedIcon (juce::Graphics& g, const char* file, juce::Rectangle<float> area, Surface surface) const;
    // icons::draw with a colour: a neutral text colour gives the multi-colour icon, the on-accent ink the "on" one, any
    // other (a state colour: recording red, disabled) the whole icon in that colour
    bool tintedIcon (juce::Graphics& g, Icon which, juce::Rectangle<float> area, juce::Colour colour) const;

    // --- material (the base draws flat shapes; a theme overrides what carries its material) ------
    // the ground behind the panels
    virtual void paintGround (juce::Graphics& g, juce::Rectangle<int> area) const;
    virtual void paintLogo (juce::Graphics& g, juce::Point<float> at, float size, juce::Colour ink, juce::Colour mark) const;
    virtual TopBarLayout topBarLayout (int width) const;
    // everything of the top bar that no component draws: the strips, the plates and windows, the wordmark
    virtual void paintTopBar (juce::Graphics& g, const TopBarLayout& layout, int width) const;
    virtual void paintGenerateButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& subtitle) const;
    // a panel's title bar (all of `bar`); `focused`: the panel the keys go to
    virtual void paintHeader (juce::Graphics& g, juce::Rectangle<int> bar, bool focused) const;
    // a tool button on a title bar (on: lit)
    virtual void paintHeaderTool (juce::Graphics& g, juce::Rectangle<float> r, Icon icon, ButtonState state) const;
    virtual void paintPlate (juce::Graphics& g, juce::Rectangle<float> r) const;   // a framed block of controls
    virtual void paintWindow (juce::Graphics& g, juce::Rectangle<float> r) const;  // a read-out window
    // a round transport button filling `r` (its rim included); `big`: the play button
    virtual void paintRoundButton (juce::Graphics& g, juce::Rectangle<float> r, Icon which, ButtonState state, bool big) const;
    virtual void paintModeButton (juce::Graphics& g, juce::Rectangle<float> r, Icon which, const juce::String& label, ButtonState state) const;
    virtual void paintToggle (juce::Graphics& g, juce::Rectangle<float> r, Icon which, ButtonState state) const;
    // value 0..1; bipolar: lit from the middle
    virtual void paintKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float value, bool bipolar, bool enabled) const;
    // the output meter: two rows of `level` (left, right; 0..1 on meterPosition's scale) and its dB scale, inside `r`
    virtual void paintOutputMeter (juce::Graphics& g, juce::Rectangle<float> r, float left, float right) const;
    // where a level in dB sits on the output meter (-48 .. +6 dB to 0..1)
    static float meterPosition (float db) noexcept;

    // --- playlist (ui/skin/SkinPlaylist.cpp) ----------------------------------------------------
    virtual int playlistHeaderWidth() const { return 176; }
    virtual int playlistRowHeight() const { return 30; }
    // a clip's body, name strip (when `r` is tall enough) and border; returns where its notes or waveform go
    virtual juce::Rectangle<float> paintClip (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour colour, bool muted) const;
    virtual void paintClipName (juce::Graphics& g, juce::Rectangle<float> strip, float clipWidth, juce::Colour colour, const juce::String& name,
                                bool muted) const;
    virtual void paintClipMark (juce::Graphics&, juce::Point<float>, juce::Colour) const {} // the theme's motif in the strip's corner
    juce::Colour clipInk (juce::Colour colour, bool muted) const;                           // notes and waveforms
    // waveforms as bars: the pixel columns of `area` the theme leaves out are clipped away
    virtual void clipToWaveColumns (juce::Graphics& g, juce::Rectangle<float> area) const;
    virtual void paintClipSelected (juce::Graphics& g, juce::Rectangle<float> r) const;
    virtual void paintLane (juce::Graphics& g, juce::Rectangle<int> r, int row) const;
    juce::Colour gridLine (int barNumber) const; // every fourth bar is the stronger line
    virtual void paintRulerGround (juce::Graphics& g, juce::Rectangle<int> r) const;
    virtual void paintRulerBar (juce::Graphics& g, float x, float height, int number, bool labelled) const;
    virtual void paintRulerSection (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name) const;
    virtual void paintRulerLoop (juce::Graphics& g, float x0, float x1, float y, bool off) const;
    virtual void paintNeedleHead (juce::Graphics& g, float x, float y) const;
    virtual void paintTrackPlate (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour track, bool selected, bool hovered) const;
    virtual void paintTrackButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& letter, bool on, bool isMute) const;
    virtual void paintTrackName (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, bool muted) const;
    // two level wells, `left` and `right` 0..1
    virtual void paintTrackMeter (juce::Graphics& g, juce::Rectangle<float> r, float left, float right) const;

    // --- mixer and effects (ui/skin/SkinMixer.cpp) ----------------------------------------------
    virtual void paintButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, ButtonState state) const;
    // an effect's row: name over a value; the light and the knob are drawn by the caller
    virtual void paintFxSlot (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& sub, bool on,
                              bool selected, bool hovered) const;
    virtual void paintGraphBox (juce::Graphics& g, juce::Rectangle<float> r) const; // a grid behind a curve

    // strip widths and the gap between strips (the mock-up's "Wide"; `layout` is mixerlayout::Layout as a number)
    virtual float mixerStripWidth (int layout) const;
    virtual float mixerMasterWidth (int layout) const;
    virtual float mixerStripGap() const { return 2.6f; }
    // the layout of a strip `width` x `height` whose left edge is at x. Parts are left out, in this order, as the strip
    // gets shorter: knob labels, the second effect line, the first effect line, the level read-outs; below
    // mixerStripLeastHeight() the Mixer scrolls. A taller strip lists more effects and lengthens the fader.
    virtual StripLayout mixerStripLayout (int x, int width, int height, StripKind kind, bool correlationBar) const;
    virtual int mixerStripLeastHeight() const { return 138; }
    virtual void paintStrip (juce::Graphics& g, const StripLayout& l, bool selected, bool inSelection, bool hovered) const;
    // the number and name band with the track's colour on top
    virtual void paintStripPlate (juce::Graphics& g, const StripLayout& l, juce::Colour track, const juce::String& number,
                                  const juce::String& name, bool selected, bool muted, int numberInset) const;
    // one effect line (`name` empty: "Empty", `emptyText` from the caller's translation)
    virtual void paintStripFx (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& emptyText,
                               bool playing, bool hovered) const;
    virtual juce::Colour mixerSendTint (int which) const;
    virtual void paintMixerKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float value, bool bipolar, juce::Colour tint,
                                 bool enabled) const;
    // the fader's slot and cap in `r` (its travel); `state`: a colour for the selected / armed cap (transparent: none)
    virtual void paintStripFader (juce::Graphics& g, juce::Rectangle<float> r, float value, juce::Colour state, bool muted) const;
    // ticks (and on the Master their dB values) at `marks`, each a height (0..1 of `r`, from the bottom) and its text
    virtual void paintStripScale (juce::Graphics& g, juce::Rectangle<float> r, const std::vector<std::pair<float, juce::String>>& marks,
                                  bool labels) const;
    // one meter column. `lit` false: the unlit column; true: only what the level lights, over it. 0 dB sits at `zero`,
    // -6 dB at `warm` (heights 0..1)
    virtual void paintStripMeter (juce::Graphics& g, juce::Rectangle<float> r, float level, float peakHold, float warm, float zero,
                                  bool lit, bool clipped, bool silenced) const;
    // "M", "S" or the arm button (`letter` empty: a dot); `lamp` the lit colour
    virtual void paintStripButton (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& letter, bool on, juce::Colour lamp,
                                   bool hovered, bool enabled) const;

    // --- browser (ui/skin/SkinBrowser.cpp) ------------------------------------------------------
    // a tab of the Browser (`file`: its icon, of resources/skin/icons)
    virtual void paintBrowserTab (juce::Graphics& g, juce::Rectangle<float> r, const char* file, bool on, bool hovered) const;
    virtual void paintSearchBox (juce::Graphics& g, juce::Rectangle<float> r, bool focused) const; // with its magnifier
    virtual void paintBrowserBranch (juce::Graphics& g, float x, float y, bool open) const;
    virtual void paintRowWave (juce::Graphics& g, float x, float centreY, const float* peaks, int count, juce::Colour c) const;
    virtual void paintPreviewBox (juce::Graphics& g, juce::Rectangle<float> r) const;
    virtual void paintPreviewWave (juce::Graphics& g, juce::Rectangle<float> r, const float* peaks, int count, float from, float to) const;

    // --- channel rack (ui/skin/SkinRack.cpp) ----------------------------------------------------
    virtual RackMetrics rackMetrics() const { return {}; }
    virtual void paintRackName (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour channel, const juce::String& name, bool selected,
                                bool muted) const;
    virtual void paintRackMotif (juce::Graphics& g, juce::Point<float> at, juce::Colour ink) const; // the channel's mark
    virtual void paintRackLamp (juce::Graphics& g, juce::Point<float> at, bool on) const;           // the mute light
    virtual void paintRackStep (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour channel, bool on, bool secondGroup) const;
    virtual void paintRackBeats (juce::Graphics& g, float x, float y, int steps, float stepWidth, float cellWidth, int playing) const;
    virtual void paintRackNotesBox (juce::Graphics& g, juce::Rectangle<float> r) const;
    virtual void paintRackAddBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label, bool hovered) const;

    // --- piano roll (ui/skin/SkinRoll.cpp) ------------------------------------------------------
    virtual int rollKeyWidth() const { return 50; }
    virtual int rollKeyHeight() const { return 11; }
    virtual void paintNote (juce::Graphics& g, juce::Rectangle<float> r, float velocity, bool selected) const;
    virtual void paintGhostNote (juce::Graphics& g, juce::Rectangle<float> r) const;
    virtual void paintVelocity (juce::Graphics& g, float x, float bottom, float height, bool selected) const;
    virtual void paintVelocityHead (juce::Graphics& g, juce::Point<float> at) const; // in the colour set
    virtual void paintRollRuler (juce::Graphics& g, juce::Rectangle<int> r) const;
    virtual void paintRollBar (juce::Graphics& g, float x, juce::Rectangle<int> ruler, const juce::String& number) const;
    // one key of the keyboard; `label` is empty on the keys without a name
    virtual void paintKey (juce::Graphics& g, juce::Rectangle<float> r, int key, bool lit, const juce::String& label) const;

private:
    bool fileIcon (juce::Graphics& g, const char* file, juce::Rectangle<float> area, const themes::SkinIconRoles& roles) const;
    const themes::SkinData& skinData;
    struct IconCache;
    std::unique_ptr<IconCache> icons;
};

Skin* active() noexcept; // nullptr: LYNX's own look
void setActive (const std::string& id); // themes::Spec::skin (message thread)
// after theme::setPalette: the colour tokens that do not come from the palette (playhead, piano keys ...)
void applyColours();

std::unique_ptr<Skin> makeAjrakhSkin (const themes::SkinData& data);

// whether `c` sits on a panel's title bar (inside a workspace panel's frame, within its top row)
bool inPanelHeader (const juce::Component& c);
constexpr const char* panelFrameProperty = "lynxPanelFrame";
constexpr int panelHeaderHeight = 32; // Workspace::titleHeight
} // namespace lynx::skin
