// A drawn theme's top bar (ui/skin/Skin.h), in place of the FL toolbar while such a theme is on (the Pattern layout). It
// places LYNX's own widgets where the theme's TopBarLayout says, so every control keeps its behaviour, menus and hints;
// the panels' customising (Edit toolbar, one row, grouped ...) belongs to the FL toolbar and waits there.
// Included at the end of MainComponent.cpp.
#include "ui/SettingsPages.h"
#include "ui/skin/Skin.h"

namespace lynx
{
namespace
{
// the ground of the extra controls' strip
struct SkinStripPlate final : juce::Component
{
    void paint (juce::Graphics& g) override
    {
        if (const auto* s = skin::active())
            s->paintPlate (g, getLocalBounds().toFloat());
    }
};

// "Generate music": drawn as the theme draws it, greyed, and doing nothing until there is a generator
struct SkinGenerateButton final : juce::Component,
                                  juce::SettableTooltipClient
{
    juce::String subtitle;

    void paint (juce::Graphics& g) override
    {
        const auto* s = skin::active();
        if (s == nullptr || getWidth() <= 0 || getHeight() <= 0)
            return;
        const auto scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        juce::Image picture (juce::Image::ARGB, juce::roundToInt ((float) getWidth() * scale), juce::roundToInt ((float) getHeight() * scale), true);
        {
            juce::Graphics into (picture);
            into.addTransform (juce::AffineTransform::scale (scale));
            s->paintGenerateButton (into, getLocalBounds().toFloat(), subtitle);
        }
        picture.desaturate();
        g.setOpacity (0.6f);
        g.drawImage (picture, getLocalBounds().toFloat());
    }
};
} // namespace

bool MainComponent::skinBar() const noexcept
{
    return skin::active() != nullptr && toolbarLook == toolbarlayout::Look::fl;
}

void MainComponent::lookAndFeelChanged()
{
    if (skinBar() != skinBarShown || skinBarShown)
    {
        resized();
        repaint();
    }
}

void MainComponent::setUpSkinParts()
{
    if (! lookPartsReady)
        setUpLookParts(); // (the loop switch and the signature box are the other layouts' parts)
    if (skinToStartButton.getParentComponent() != nullptr)
        return;
    skinExtrasPlate = std::make_unique<SkinStripPlate>();
    addChildComponent (*skinExtrasPlate);
    auto generate = std::make_unique<SkinGenerateButton>();
    generate->setTooltip (tr ("Generate music is not available yet"));
    generate->setEnabled (false);
    addChildComponent (*generate);
    skinGenerate = std::move (generate);
    for (auto* b : { &skinToStartButton, &skinSettingsButton })
    {
        addChildComponent (b);
        b->setMouseClickGrabsKeyboardFocus (false);
        b->setWantsKeyboardFocus (false);
    }
    skinToStartButton.setTooltip (tr ("Stop and return to the start (double-click: back to the start and all notes off)"));
    skinToStartButton.onClick = [this] { stopAndRewind (true); };
    skinSettingsButton.setTooltip (tr ("Settings"));
    skinSettingsButton.onClick = [this] { openSettings ((int) SettingsPage::general); };
}

void MainComponent::layoutSkinToolbar()
{
    const auto& s = *skin::active();
    setUpSkinParts();
    skinBarShown = true;
    skinLayout = s.topBarLayout (getWidth());
    const auto& l = skinLayout;
    const auto visible = toolbarLayout.visible;
    toolbarHeight = visible ? l.height : l.menuRow;
    pinRowHeight = 0;
    panelBounds = {};
    dividers.clear();
    snapLabelArea = patternLabelArea = transportArea = modeArea = fixedToolbarArea = {};

    // everything of the toolbar off; what the theme places comes back below
    std::vector<juce::Component*> all { &newButton, &openButton, &saveButton, &exportButton, &undoButton, &redoButton, &audioEditorButton, &playButton,
                                        &stopButton, &recordButton, &recordMenuButton, &patternModeButton, &songModeButton, &metronomeButton,
                                        &typingPianoButton, &countInButton, &waitInputButton, &blendButton, &tapTempoButton, &loopRecordButton,
                                        &stepEditButton, &punchButton, &tempoDisplay, &patternBox, &newPatternButton, &patternMenuButton,
                                        &pluginPickerButton, &timeDisplay, &secondaryTime, &songPosition, &masterVolume, &masterPitch, &perfMeter,
                                        &chordPanel, &keyPanel, &output, &tweakReadout, &midiLight, &multilinkButton, &linkToggle, &gridBox,
                                        &snapToggleButton, &pinnedBar, &workTimePanel, &overflowButton, &paletteButton, &layoutSwitchButton,
                                        skinExtrasPlate.get(), skinGenerate.get(), &skinToStartButton, &skinSettingsButton, &hintBar };
    for (auto& b : panelButtons)
        all.push_back (&b);
    for (auto* c : lookOnlyParts())
        all.push_back (c);
    for (auto* c : all)
        c->setVisible (false);

    for (auto* c : getChildren())
        if (auto* b = dynamic_cast<IconButton*> (c))
            b->setFlTileBackdrop (nullptr);

    auto put = [] (juce::Component& c, juce::Rectangle<int> r) {
        c.setBounds (r);
        c.setVisible (! r.isEmpty());
    };
    auto button = [&put] (IconButton& b, juce::Rectangle<int> r, IconButton::SkinStyle style) {
        b.setSkinStyle (style);
        put (b, r);
    };
    using Style = IconButton::SkinStyle;

    // the menu row
    menuBar.getProperties().set ("lynxSkinMenuBar", true);
    menuBar.getProperties().set ("lynxFlMenuBar", false);
    int menuWidth = 0;
    for (const auto& name : getMenuBarNames())
        menuWidth += getLookAndFeel().getMenuBarItemWidth (menuBar, 0, name);
    if (! menuRowHidden)
    {
        menuBar.setVisible (true);
        menuBar.setBounds (l.menuX - l.menuItemGap / 2, 0, menuWidth + 2, l.menuRow);
        menuBar.resized();
    }
    else
        menuBar.setVisible (false);
    hintBar.skinned = true;
    put (hintBar, l.hint.withLeft (juce::jmax (l.hint.getX(), menuRowHidden ? 0 : menuBar.getRight() + 16)));
    // (a narrow window: the project name moves right of the menu, or goes where there is no room for it)
    const auto titleX = juce::jmax (l.title.getX(), menuRowHidden ? 0 : menuBar.getRight() + 16);
    const auto titleRoom = l.undo.getX() - 8 - titleX;
    titleArea = titleRoom >= 80 ? juce::Rectangle<int> (titleX, l.title.getY(), titleRoom, l.title.getHeight()) : juce::Rectangle<int>();
    perfMeter.skinned = true;
    put (perfMeter, l.readouts);
    button (undoButton, l.undo, Style::plain);
    button (redoButton, l.redo, Style::plain);
    button (saveButton, l.save, Style::plain);
    button (exportButton, l.exportAudio, Style::plain);
    button (paletteButton, l.search, Style::plain);
    button (skinSettingsButton, l.settings, Style::plain);
    if (! visible)
        return;

    button (skinToStartButton, l.toStart, Style::round);
    button (stopButton, l.stop, Style::round);
    button (playButton, l.play, Style::bigRound);
    button (recordButton, l.record, Style::round);
    button (cycleButton, l.loop, Style::round);
    cycleButton.setIcon (Icon::loop);
    patternModeButton.setText (tr ("Pattern"));
    button (patternModeButton, l.patternMode, Style::mode);
    button (songModeButton, l.songMode, Style::mode);

    timeDisplay.skinned = tempoDisplay.skinned = signatureBox.skinned = keyPanel.skinned = true;
    masterVolume.skinned = masterPitch.skinned = output.skinned = true;
    put (timeDisplay, l.position);
    put (tempoDisplay, l.tempo);
    put (signatureBox, l.signature);
    put (keyPanel, l.key);
    put (masterVolume, l.masterPlate);
    put (masterPitch, l.pitchPlate);
    put (output, l.meterPlate);
    put (*skinGenerate, l.generate);

    IconButton* record[] { &metronomeButton, &countInButton, &typingPianoButton, &waitInputButton, &loopRecordButton, &stepEditButton };
    IconButton* windows[] { &panelButtons[(std::size_t) workspace::Panel::playlist], &panelButtons[(std::size_t) workspace::Panel::channelRack],
                            &panelButtons[(std::size_t) workspace::Panel::pianoRoll], &panelButtons[(std::size_t) workspace::Panel::mixer],
                            &panelButtons[(std::size_t) workspace::Panel::browser], &pluginPickerButton };
    for (std::size_t i = 0; i < 6; ++i)
    {
        button (*record[i], l.recordToggles[i], Style::toggle);
        button (*windows[i], l.windowToggles[i], Style::toggle);
    }
    layoutSkinExtras();
    skinBarTick();
}

// the controls the mock-up's bar has no place for, in a strip under it (they belong in the panel headers)
void MainComponent::layoutSkinExtras()
{
    const auto& l = skinLayout;
    IconButton* toggles[] { &punchButton, &blendButton, &recordMenuButton, &tapTempoButton, &audioEditorButton };
    std::vector<juce::Component*> parts { &snapToggleButton, &gridBox, &patternBox, &newPatternButton, &patternMenuButton, &midiLight };
    for (auto* b : toggles)
        parts.push_back (b);
    if (! skinExtrasShown)
    {
        skinExtrasPlate->setVisible (false);
        for (auto* c : parts)
            c->setVisible (false);
        return;
    }
    auto put = [] (juce::Component& c, juce::Rectangle<int> r) {
        c.setBounds (r);
        c.setVisible (true);
        c.toFront (false);
    };
    put (*skinExtrasPlate, l.extrasPlate);
    for (std::size_t i = 0; i < std::size (toggles); ++i)
    {
        toggles[i]->setSkinStyle (IconButton::SkinStyle::toggle);
        put (*toggles[i], l.extraToggles[i]);
    }
    for (auto* b : { &snapToggleButton, &newPatternButton, &patternMenuButton })
        b->setSkinStyle (IconButton::SkinStyle::toggle);
    put (snapToggleButton, l.snap);
    put (gridBox, l.grid);
    put (patternBox, l.pattern);
    put (newPatternButton, l.newPattern);
    put (patternMenuButton, l.patternMenu);
    put (midiLight, l.extraToggles[5]);
}

// back to the FL toolbar (another theme, or the Simple / Clip-launch layout)
void MainComponent::leaveSkinToolbar()
{
    skinBarShown = false;
    hintBar.skinned = perfMeter.skinned = timeDisplay.skinned = tempoDisplay.skinned = signatureBox.skinned = false;
    keyPanel.skinned = masterVolume.skinned = masterPitch.skinned = output.skinned = false;
    skinToStartButton.setVisible (false);
    skinSettingsButton.setVisible (false);
    skinExtrasPlate->setVisible (false);
    skinGenerate->setVisible (false);
    menuBar.getProperties().set ("lynxSkinMenuBar", false);
    menuBar.getProperties().set ("lynxMenuLaidOut", juce::var());
    for (auto* b : { &newButton, &openButton, &saveButton, &exportButton, &undoButton, &redoButton, &audioEditorButton, &playButton, &stopButton,
                     &recordButton, &recordMenuButton, &patternModeButton, &songModeButton, &metronomeButton, &typingPianoButton, &countInButton,
                     &waitInputButton, &blendButton, &tapTempoButton, &loopRecordButton, &stepEditButton, &punchButton, &newPatternButton,
                     &patternMenuButton, &pluginPickerButton, &snapToggleButton })
        b->setLook (IconButton::Look::standard);
    for (auto& b : panelButtons)
        b.setLook (IconButton::Look::standard);
    paletteButton.setLook (IconButton::Look::standard);
    cycleButton.setIcon (Icon::cycle);
    for (auto* c : std::initializer_list<juce::Component*> { &hintBar, &perfMeter, &gridBox, &patternBox })
        c->setVisible (true);
    applyToolbarLook();
    applyIconSizing (toolbarlayout::effectiveIconSize (toolbarLayout.iconSize, getWidth()));
}

// the theme bar's own read-outs, from the main window's timer
void MainComponent::skinBarTick()
{
    const auto& song = engine.getSong();
    refreshPanelButtons(); // (the window switches light while their panel is open)
    {
        const auto key = projectkey::get (song);
        const auto bpm = juce::String (juce::roundToInt (engine.displayedTempo()));
        const auto subtitle = key ? tr ("{0} s at {1} BPM in {2}", { "60", bpm, keyLabel (*key) }) : tr ("{0} s at {1} BPM", { "60", bpm });
        if (auto& generate = static_cast<SkinGenerateButton&> (*skinGenerate); generate.subtitle != subtitle)
        {
            generate.subtitle = subtitle;
            generate.repaint();
        }
    }
    cycleButton.setToggleState (song.hasLoop() && ! song.loopOff, juce::dontSendNotification);
    signatureBox.update();
    if (const auto loop = timeDisplay.skinLoopText(); loop != skinLoopShown)
    {
        skinLoopShown = loop;
        timeDisplay.repaint();
    }
    const auto db = output.skinPeakDb();
    perfMeter.setSkinOutput ((db <= -99.0f ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x92\xe2\x88\x9e"))
                                           : juce::String (db, 1).replace ("-", juce::String::charToString (0x2212)))
                             + " dB");
}

void MainComponent::paintSkinToolbar (juce::Graphics& g)
{
    const auto& s = *skin::active();
    s.paintGround (g, getLocalBounds().withTrimmedTop (toolbarHeight));
    if (toolbarLayout.visible)
        s.paintTopBar (g, skinLayout, getWidth());
    else
    {
        g.setColour (juce::Colour (s.col().field));
        g.fillRect (0, 0, getWidth(), skinLayout.menuRow);
    }
    if (! titleArea.isEmpty())
    {
        const auto name = (engine.isModified() ? juce::String ("* ") : juce::String()) + (projectName.isNotEmpty() ? projectName : tr ("Untitled"));
        skin::TextStyle style;
        style.px = 18.0f;
        style.weight = 600;
        style.face = skin::Face::title;
        style.maxWidth = (float) titleArea.getWidth();
        s.text (g, name, (float) titleArea.getX(), 23.0f, juce::Colour (s.col().text), style);
    }
}

// "96" over "BPM"
void MainComponent::TempoDisplay::paintSkinned (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const auto tempo = std::round (linksync::displayTempo (engine.displayedTempo()) * 100.0) / 100.0;
    const auto number = std::abs (tempo - std::round (tempo)) < 0.005 ? juce::String ((int) std::round (tempo)) : juce::String (tempo, 2);
    decimalsX = 0.0f; // (a drag anywhere moves whole BPM)
    skin::TextStyle value;
    value.px = 23.0f;
    value.face = skin::Face::title;
    value.align = skin::Align::centre;
    value.maxWidth = (float) getWidth() - 1.0f;
    s.text (g, number, (float) getWidth() * 0.5f, 26.0f, juce::Colour (s.col().headT), value);
    skin::TextStyle caption;
    caption.px = 12.5f;
    caption.align = skin::Align::centre;
    s.text (g, "BPM", (float) getWidth() * 0.5f, 44.0f, juce::Colour (s.col().text2), caption);
}
} // namespace lynx
