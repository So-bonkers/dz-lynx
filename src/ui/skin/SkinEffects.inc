// The effects panel under a drawn theme (included by MixerComponent.cpp: it works on EffectsPanel's own rows). Sizes are
// the mock-up's fxPanel(); what it does not show (input, the selected effect's knobs, the EQ, the output) stays.
namespace
{
constexpr int skinSlotStep = 42;
}

void EffectsPanel::setHosted (bool shouldBeHosted)
{
    hosted = shouldBeHosted;
    refit();
    repaint();
}

int EffectsPanel::topInset() const { return hosted ? skin::panelHeaderHeight + 4 : panelHeader; }
int EffectsPanel::slotsTop() const { return topInset() + inputRowHeight; }
int EffectsPanel::slotStep() const { return skin::active() != nullptr ? skinSlotStep : slotHeight; }

int EffectsPanel::shownRows() const
{
    // while a slot is being dragged every place is there to drop on
    if (skin::active() == nullptr || (dragSlot >= 0 && dropSlot >= 0))
        return flEffectSlots;
    int last = -1;
    if (const auto* s = slots())
        for (int i = 0; i < (int) s->size(); ++i)
            last = juce::jmax (last, rowOf (i));
    return juce::jlimit (0, flEffectSlots, last + 1 - firstRow());
}

void EffectsPanel::addEffectFromButton (const juce::MouseEvent&)
{
    int row = 0;
    while (row < rowCount() && effectIn (row) >= 0)
        ++row;
    if (row >= rowCount())
    {
        if (rowCount() >= maxEffectSlots)
            return;
        addSlotRow();
    }
    showAddMenu (row);
}

void EffectsPanel::paintSkinnedHead (juce::Graphics& g)
{
    const auto& look = *skin::active();
    const auto& song = engine.getSong();
    if (track < 0 || track >= (int) song.mixer.size())
        return;
    look.paintHeader (g, { 0, 0, getWidth(), skin::panelHeaderHeight }, false);
    look.icon (g, Icon::plugin, { 11.0f, 7.0f, 16.0f, 16.0f }, skin::Surface::head);
    skin::TextStyle title;
    title.px = 14.5f;
    title.weight = 700;
    title.face = skin::Face::title;
    title.maxWidth = (float) getWidth() - 100.0f;
    look.text (g, tr ("{0} effects", { lynx::utf8text::toJuce (song.mixer[(std::size_t) track].name) }), 34.0f, 20.0f,
               juce::Colour (look.col().headT), title);
    skin::TextStyle count;
    count.px = 12.5f;
    count.align = skin::Align::right;
    const auto used = slots() != nullptr ? (int) slots()->size() : 0;
    look.text (g, tr ("{0} of {1}", { juce::String (used), juce::String (rowCount()) }), (float) getWidth() - 12.0f, 20.0f,
               juce::Colour (look.col().headT2), count);
}

void EffectsPanel::paintSkinnedSlot (juce::Graphics& g, int row)
{
    const auto& look = *skin::active();
    const auto r = slotBounds (row).toFloat();
    const auto i = effectIn (row);
    const auto hovered = row == hoverSlot && dragSlot < 0;
    const auto lamp = ledBounds (row).toFloat().getCentre();
    if (i < 0)
    {
        look.paintFxSlot (g, r, tr ("Slot {0}", { juce::String (row + 1) }), {}, false, false, hovered);
        look.paintRackLamp (g, lamp, false);
        return;
    }

    const auto& slot = (*slots())[(std::size_t) i];
    auto name = quickpick::slotName (engine, slot);
    if (slot.look != 0)
        name << " " << tr ("(look)");
    if (goals::active (slot))
        name << " (" << (slot.goal == goals::punch ? trc ("@one-knob effect: Punch") : tr (goals::name (slot.goal))) << ")";
    if (slot.sidechain > 0 && slot.sidechain < (int) engine.getSong().mixer.size())
        name << juce::String::fromUTF8 (" \xe2\x86\x90 ") << lynx::utf8text::toJuce (engine.getSong().mixer[(std::size_t) slot.sidechain].name);

    // the line under the name: what matters about the slot now, else its first setting
    const auto lowLatency = engine.isSlotLowLatencyBypassed (track, i);
    const auto& info = effectInfo (slot.kind);
    juce::StringArray sub;
    if (lowLatency)
        sub.add (tr ("LOW LAT"));
    if (slot.isSubstitute())
        sub.add ("LYNX");
    if (engine.slotDelta (track, i))
        sub.add (juce::String::fromUTF8 ("\xce\x94"));
    if (sub.isEmpty() && slot.kind != EffectKind::plugin && ! info.params.empty() && slot.params.size() > 0)
        if (const auto spec = specFor (0, i); spec.toText != nullptr)
            sub.add (tr (info.params[0].name) + " " + spec.toText (slot.params[0]));
    look.paintFxSlot (g, r, name, sub.joinIntoString ("  "), slot.enabled, i == selectedSlot, hovered);

    look.paintRackLamp (g, lamp, slot.enabled && ! lowLatency);
    if (slot.lockState)
        paintLockedLed (g, juce::Rectangle<float> (12.0f, 12.0f).withCentre (lamp));
    if (hovered && hoverArrow)
        g.setColour (juce::Colour (look.col().text));
    else
        g.setColour (juce::Colour (look.col().text2).withAlpha (hovered ? 1.0f : 0.45f));
    const auto a = arrowBounds (row).toFloat().withSizeKeepingCentre (5.0f, 8.0f);
    juce::Path tri;
    tri.addTriangle (a.getX(), a.getY(), a.getRight(), a.getCentreY(), a.getX(), a.getBottom());
    g.fillPath (tri);
    look.paintKnob (g, mixBounds (row).toFloat().getCentre(), 9.0f, slot.mix, false, slot.enabled);
}
