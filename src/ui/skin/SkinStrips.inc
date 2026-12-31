// The Mixer's strips under a drawn theme: the component's side of skin::Skin::mixerStripLayout and paintStrip*.
// Included by ui/MixerComponent.cpp. Every area function, hit test and accessibility stand-in of MixerStrips reads
// skinStrip(t), so what is drawn is what is clicked.

namespace
{
juce::String minusSigns (const juce::String& s) { return s.replace ("-", juce::String::fromUTF8 ("\xe2\x88\x92")); }

// the dB values printed beside the Master's meter (the mock-up's), where the meter's own law puts them
std::vector<std::pair<float, juce::String>> stripScaleMarks (float height)
{
    std::vector<std::pair<float, juce::String>> marks;
    auto last = 2.0f * height;
    const auto infinity = juce::String::fromUTF8 ("\xe2\x88\x9e");
    for (const auto db : { 6, 0, -6, -12, -24, -48 })
    {
        const auto at = lynx::meters::scalePosition ((float) db);
        if (at > 1.001f || at * height < 10.0f || (last - at) * height < 10.0f)
            continue;
        last = at;
        marks.emplace_back (at, minusSigns ((db > 0 ? "+" : "") + juce::String (db)));
    }
    marks.emplace_back (0.0f, infinity);
    return marks;
}
} // namespace

// The return inserts: those a send from an insert that also plays to the Master goes into (parallel effects such as a
// reverb or a delay; a submix bus is not one), and imported Live returns. The first two get the strips' send knobs.
void MixerStrips::findReturns()
{
    skinReturns.clear();
    const auto& mixer = engine.getSong().mixer;
    std::vector<char> is (mixer.size(), 0);
    for (std::size_t t = 1; t < mixer.size(); ++t)
    {
        if (mixer[t].liveReturn)
            is[t] = 1;
        if (mixer[t].toMaster)
            for (const auto& send : mixer[t].sends)
                if (send.target > 0 && send.target < (int) mixer.size())
                    is[(std::size_t) send.target] = 1;
    }
    for (std::size_t t = 1; t < mixer.size() && skinReturns.size() < 2; ++t)
        if (is[t])
            skinReturns.push_back ((int) t);
}

int MixerStrips::sendTarget (Part part) const noexcept
{
    const auto i = (std::size_t) (part == Part::sendB ? 1 : 0);
    return i < skinReturns.size() ? skinReturns[i] : -1;
}

// A return's letter, for its plate and the knobs that feed it ("R" of Reverb): empty when it has no name of its own or
// both returns start with the same letter (then the numbers are used)
juce::String MixerStrips::returnLetter (int track) const
{
    const auto& mixer = engine.getSong().mixer;
    const auto letterOf = [&mixer] (int t) {
        const auto name = lynx::utf8text::toJuce (mixer[(std::size_t) t].name).trim();
        return name.isEmpty() || name.startsWith ("Insert ") || ! juce::CharacterFunctions::isLetter (name[0]) ? juce::String()
                                                                                                             : name.substring (0, 1).toUpperCase();
    };
    const auto found = std::find (skinReturns.begin(), skinReturns.end(), track);
    if (found == skinReturns.end() || track >= (int) mixer.size())
        return {};
    if (skinReturns.size() == 2 && letterOf (skinReturns[0]) == letterOf (skinReturns[1]))
        return {};
    return letterOf (track);
}

int MixerStrips::skinWidth (int t) const
{
    const auto* s = skin::active();
    if (isFoldTab (t))
        return foldTabWidth;
    return juce::roundToInt (t == 0 ? s->mixerMasterWidth ((int) layout) : s->mixerStripWidth ((int) layout));
}

// a strip's width with the gap after it: the mock-up's fractional pitch, spread over whole pixels
int MixerStrips::skinPitch (int t) const
{
    const auto* s = skin::active();
    if (isFoldTab (t))
        return foldTabWidth;
    if (t == 0)
        return skinWidth (0) + 4;
    const auto pitch = s->mixerStripWidth ((int) layout) + s->mixerStripGap();
    if (t < 0)
        return juce::roundToInt (pitch);
    return juce::roundToInt ((float) t * pitch) - juce::roundToInt ((float) (t - 1) * pitch);
}

bool MixerStrips::routingShown() const noexcept { return getHeight() >= 238 + laneHeight; }

skin::StripKind MixerStrips::skinKind (int t) const
{
    if (t == 0)
        return skin::StripKind::master;
    if (t < 0 || skinReturns.empty() || skinWidth (t) < 90 || std::find (skinReturns.begin(), skinReturns.end(), t) != skinReturns.end())
        return skin::StripKind::plain;
    return skin::StripKind::sending;
}

skin::StripLayout MixerStrips::skinStrip (int t) const
{
    auto l = skin::active()->mixerStripLayout (stripX (t), skinWidth (t), laneTop(), skinKind (t), showCorrelation);
    if (l.sendA.isEmpty())
        return l;
    if (skinReturns.size() < 2) // one return: one send knob
    {
        l.sendB = {};
        l.sendBKnob = {};
    }
    return l;
}

// the "+" after the last insert
juce::Rectangle<int> MixerStrips::skinAddBox() const
{
    return { stripX ((int) engine.getSong().mixer.size()), 0, 34, 26 };
}

MixerStrips::Part MixerStrips::skinPartAt (int t, juce::Point<int> p) const
{
    const auto& song = engine.getSong();
    if (t == (int) song.mixer.size())
        return skinAddBox().contains (p) ? Part::add : Part::none;
    if (t < 0 || t > (int) song.mixer.size())
        return Part::none;
    if (isFoldTab (t))
        return Part::tab;
    if (t > 0 && t < (int) foldHead.size() && foldHead[(std::size_t) t] && foldArea (t).contains (p))
        return Part::fold;
    const auto l = skinStrip (t);
    const auto sending = selected > 0 && t != selected && selected < (int) song.mixer.size() && routingShown();
    const auto& track = song.mixer[(std::size_t) t];
    if (t > 0 && track.inputChannel >= 0 && inputArea (t).expanded (0, 2).contains (p))
        return Part::input;
    if (l.arm.contains (p))
        return Part::arm;
    if (l.mute.contains (p))
        return Part::mute;
    if (l.solo.contains (p))
        return t > 0 ? Part::solo : Part::body;
    if (insertsArea (t).contains (p))
        return Part::inserts;
    if (latencyIcon (t).contains (p))
        return Part::latency;
    if (invertIcon (t).contains (p))
        return Part::invert;
    if (swapIcon (t).contains (p))
        return Part::swap;
    if (l.plate.contains (p))
        return Part::header;
    if (l.pan.contains (p))
        return Part::pan;
    if (l.sendA.contains (p))
        return Part::sendA;
    if (l.sendB.contains (p))
        return Part::sendB;
    if (sending && routeArea (t).contains (p) && (song.routes (selected, t) || song.canRoute (selected, t)))
        return Part::route;
    if (sending && sendArea (t).contains (p) && song.routes (selected, t))
        return Part::send;
    if (l.fader.expanded (0, 6).contains (p))
        return Part::fader;
    if (l.meter.contains (p))
        return Part::meter;
    return Part::body;
}

void MixerStrips::paintSkinStrip (juce::Graphics& g, int t)
{
    const auto& s = *skin::active();
    const auto& c = s.col();
    const auto col = [] (std::uint32_t argb) { return juce::Colour (argb); };
    const auto& song = engine.getSong();
    const auto& track = song.mixer[(std::size_t) t];
    const auto l = skinStrip (t);
    const auto isSelected = t == selected;
    const auto inSelection = std::binary_search (selection.begin(), selection.end(), t);
    const auto hovered = [this, t] (Part p) { return hoverTrack == t && hoverPart == p; };
    const auto needs = [&g] (juce::Rectangle<int> area) { return ! area.isEmpty() && g.clipRegionIntersects (area.expanded (3)); };
    const auto x = (float) l.strip.getX(), w = (float) l.strip.getWidth();

    s.paintStrip (g, l, isSelected, inSelection, hoverTrack == t);
    if (headerDragged && headerDragTrack == t)
    {
        g.setColour (col (c.acc));
        g.drawRect (l.strip.reduced (1), 1);
    }

    if (needs (l.plate))
    {
        const auto letter = returnLetter (t);
        const auto number = t == 0 ? juce::String ("M") : letter.isNotEmpty() ? letter : juce::String (t);
        const auto name = lynx::utf8text::toJuce (track.name);
        const auto folds = t < (int) foldHead.size() && foldHead[(std::size_t) t];
        const auto standIn = engine.insertPlaysStandIn (t);
        const auto pluginOff = ! standIn && (engine.insertPluginOff (t) || engine.insertDeactivated (t));
        const auto own = trackicons::iconFor (track.icon);
        const auto lead = folds ? 10 : 0;
        const auto marks = (standIn || pluginOff || own != trackicons::Icon::none) && l.plate.getWidth() > 70;
        s.paintStripPlate (g, l, col (track.colour != 0 ? track.colour : t == 0 ? c.text : c.line2), number, name, isSelected, track.muted, lead);
        const auto ink = col (isSelected ? c.onAcc : c.text2);
        if (folds)
        {
            const auto box = foldArea (t).toFloat();
            const auto at = box.getCentre();
            icons::draw (g, Icon::chevronDown,
                         juce::Rectangle<float> (10.0f, 10.0f).withCentre (at).transformedBy (juce::AffineTransform::rotation (
                             (mixerops::isFolded (song, t) ? -1.0f : 1.0f) * juce::MathConstants<float>::halfPi, at.x, at.y)),
                         ink);
        }
        if (marks)
        {
            const juce::Rectangle<float> at (x + (float) lead + 7.0f + s.textWidth (number, { 11.5f, 700 }) + 3.0f, 7.0f, 12.0f, 12.0f);
            if (standIn)
                drawStandInTag (g, at);
            else if (pluginOff)
                ui::drawPluginOffTag (g, at);
            else if (at.getRight() + 4.0f < x + w - 8.0f - s.textWidth (name, { 12.0f, 700 }))
                ui::drawTrackIcon (g, own, at, ink);
        }
    }

    // the insert's effects (the list the "insert effects on the strips" view edits: click, drag, wheel, right-click)
    if (const auto box = insertsArea (t); needs (box))
    {
        const auto& fx = track.effects;
        const auto effects = (int) fx.size();
        const auto rows = box.getHeight() / skin::StripMetrics::fxRow;
        const auto first = insertsFirst (t);
        const auto empty = tr ("Empty");
        for (int r = 0; r < rows; ++r)
        {
            const auto item = first + r;
            const auto row = box.withTrimmedTop (r * skin::StripMetrics::fxRow).withHeight (skin::StripMetrics::fxRow).toFloat();
            juce::String name, more;
            auto playing = false;
            if (item < effects)
            {
                name = quickpick::slotName (engine, fx[(std::size_t) item]);
                playing = fx[(std::size_t) item].enabled && track.effectsOn;
                if (r == rows - 1 && effects > item + 1) // more below: the wheel scrolls the list
                    more = "+" + juce::String (effects - item - 1);
            }
            const auto under = hovered (Part::inserts) && hoverInsertItem == (item < effects ? item : trackinserts::addRow);
            s.paintStripFx (g, more.isEmpty() ? row : row.withTrimmedRight (18.0f), name, empty, playing, under);
            if (more.isNotEmpty())
                s.text (g, more, row.getRight() - 1.0f, row.getY() + 11.0f, col (c.text2), { 10.5f, 600, skin::Face::ui, skin::Align::right });
        }
        if (insertsDragging && insertsDropTrack == t && insertsDropAt >= 0)
        {
            const auto y = box.getY() + (insertsDropAt - first) * skin::StripMetrics::fxRow;
            g.setColour (col (c.acc));
            g.fillRect (box.getX(), juce::jlimit (box.getY(), box.getBottom() - 2, y - 1), box.getWidth(), 2);
        }
    }

    // the input level of an insert with an audio source
    if (t > 0 && track.inputChannel >= 0 && (std::size_t) t < inputLevels.size() && needs (l.input))
    {
        const auto bar = l.input.toFloat();
        g.setColour (col (c.field));
        g.fillRect (bar);
        const auto level = inputLevels[(std::size_t) t];
        g.setColour (col (level >= 0.99f ? c.now : c.m1));
        g.fillRect (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level, -60.0f) + 60.0f) / 60.0f)));
    }

    // knobs
    const auto& shownValues = engine.getAutomationDisplay();
    const auto label = [&] (juce::Point<float> at, const juce::String& text) {
        if (l.labelBaseline > 0)
            s.text (g, text, at.x, (float) l.labelBaseline, col (c.text2), { 10.5f, 500, skin::Face::ui, skin::Align::centre, 0.0f });
    };
    if (needs (l.pan.getUnion (l.sendA).getUnion (l.sendB)))
    {
        s.paintKnob (g, l.panKnob, l.panRadius, shownValues.shown (AutomationTarget { AutomationTargetKind::mixerPan, t }, (track.pan + 1.0f) * 0.5f),
                     true, true);
        label (l.panKnob, t == 0 ? tr ("Balance") : tr ("Pan"));
        for (const auto part : { Part::sendA, Part::sendB })
        {
            const auto area = part == Part::sendA ? l.sendA : l.sendB;
            const auto at = part == Part::sendA ? l.sendAKnob : l.sendBKnob;
            const auto to = sendTarget (part);
            if (area.isEmpty() || to < 0)
                continue;
            const auto routed = song.routes (t, to);
            const auto value = routed ? shownValues.shown (AutomationTarget { AutomationTargetKind::mixerSend, t, to },
                                                           faderPosition (song.routeLevel (t, to)))
                                      : 0.0f;
            s.paintMixerKnob (g, at, l.sendRadius, value, false, s.mixerSendTint (part == Part::sendA ? 0 : 1), routed || song.canRoute (t, to));
            const auto letter = returnLetter (to);
            label (at, letter.isNotEmpty() ? letter : juce::String (to));
            if (routed && song.sendPre (t, to)) // a pre-fader send
                s.text (g, "P", at.x + 8.0f, at.y - 7.0f, col (c.acc), { 9.0f, 700 });
        }
    }
    // states the mock-up has no control for, marked only while they are set (a click acts on them)
    if (const auto area = invertIcon (t); needs (area))
        s.text (g, juce::String::fromUTF8 ("\xc3\x98"), (float) area.getCentreX(), (float) area.getBottom() - 2.0f, col (c.acc),
                { 11.0f, 700, skin::Face::ui, skin::Align::centre });
    if (const auto area = swapIcon (t); needs (area))
        s.text (g, juce::String::fromUTF8 ("\xe2\x87\x84"), (float) area.getCentreX(), (float) area.getBottom() - 2.0f, col (c.acc),
                { 11.0f, 700, skin::Face::ui, skin::Align::centre });
    if (const auto area = latencyIcon (t); needs (area))
    {
        g.setColour (col (c.acc));
        const auto clock = area.toFloat().reduced (1.5f);
        g.drawEllipse (clock, 1.2f);
        g.fillRect (clock.getCentreX() - 0.6f, clock.getY() + 1.5f, 1.2f, clock.getHeight() * 0.5f - 1.5f);
        g.fillRect (clock.getCentreX(), clock.getCentreY() - 0.6f, clock.getWidth() * 0.3f, 1.2f);
    }
    if (t == 0 && engine.getLatencySamples() > 0 && w > 100.0f) // compensated latency (PDC) on the Master
    {
        const auto ms = 1000.0 * engine.getLatencySamples() / juce::jmax (1.0, engine.getTransport().sampleRate.load());
        s.text (g, juce::String (ms, 1) + " ms", x + w - 6.0f, l.panKnob.y + 4.0f, col (c.text2), { 10.0f, 500, skin::Face::ui, skin::Align::right, w * 0.5f - 26.0f });
    }

    // fader, scale and meter
    if (needs (l.fader.expanded (2, 10).getUnion (l.meter).getUnion (l.scale.expanded (24, 8))))
    {
        const auto volume = shownVolume (t);
        const auto armed = t > 0 && engine.isInsertArmed (t);
        const auto rail = l.fader.toFloat();
        if (! l.scale.isEmpty())
            s.paintStripScale (g, l.scale.toFloat(), stripScaleMarks ((float) l.scale.getHeight()), l.scaleLabels);
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto bar = meterBar (t, ch);
            if (! meterWaveforms)
                s.paintStripMeter (g, bar.toFloat(), 0.0f, 0.0f, 0.0f, 0.0f, false, false, false);
            if (! cachePainting && ! meterWaveforms)
                paintMeterLevel (g, t, ch, bar);
        }
        if (! cachePainting && meterWaveforms)
            paintMeterWave (g, t, l.meter);
        if (hovered (Part::meter))
        {
            g.setColour (col (c.text2).withAlpha (0.5f));
            g.drawRect (l.meter.expanded (1), 1);
        }
        if (const auto gr = gainReduction (t); gr >= 0.0f) // the strip's own dynamics: hanging down from the top
        {
            const auto bar = grArea (t);
            g.setColour (col (c.acc));
            g.fillRect (bar.withHeight (juce::roundToInt (gr * (float) bar.getHeight())));
        }
        const auto capHot = hovered (Part::fader) || (dragTrack == t && dragPart == Part::fader);
        s.paintStripFader (g, rail, volume, armed ? col (c.now) : capHot ? col (c.led) : juce::Colour(), track.muted);
        if (t > 0 && ! song.vcas.empty()) // a VCA member: a tick where the level that plays sits
            if (const auto gain = mixerops::vcaGain (song, t); gain != 1.0f)
            {
                g.setColour (col (c.m1));
                g.fillRect (rail.getCentreX() - 8.0f, rail.getBottom() - faderPosition (faderGain (volume) * gain) * rail.getHeight() - 1.0f, 16.0f, 2.0f);
            }
        if (const auto text = mixeroutput::badge (engine, t); text.isNotEmpty()) // a hardware output target
        {
            const juce::Rectangle<float> badge (x + w - 46.0f, rail.getY() - 2.0f, 42.0f, 12.0f);
            g.setColour (col (c.field));
            g.fillRect (badge);
            s.text (g, text, badge.getCentreX(), badge.getY() + 9.5f, col (c.m1), { 9.0f, 700, skin::Face::ui, skin::Align::centre, badge.getWidth() });
        }
    }
    if (showCorrelation && needs (l.correlation))
        paintCorrelation (g, t);

    // the level read-outs: the fader's value and the highest peak since a reset (a click on it resets)
    if (needs (l.gain))
        s.text (g, minusSigns (faderToDb (shownVolume (t))), x + 8.0f, (float) l.strip.getBottom() - 27.0f, col (c.text),
                { 11.5f, 600, skin::Face::ui, skin::Align::left, (float) l.gain.getWidth() - 2.0f });
    if (needs (l.peak))
    {
        const auto peak = (std::size_t) t < peakHeld.size() ? peakHeld[(std::size_t) t] : 0.0f;
        const auto db = juce::Decibels::gainToDecibels (peak, -100.0f);
        s.text (g, peak > 1.0e-5f ? minusSigns ((db > 0.0f ? "+" : "") + juce::String (db, 1)) : juce::String::fromUTF8 ("\xe2\x88\x92\xe2\x88\x9e"),
                x + w - 7.0f, (float) l.strip.getBottom() - 27.0f, col (db > 0.0f && peak > 0.0f ? c.now : c.text2),
                { 11.0f, 500, skin::Face::ui, skin::Align::right });
    }

    // mute, solo (the Master has none) and arm
    if (needs (l.mute.getUnion (l.arm)))
    {
        s.paintStripButton (g, l.mute.toFloat(), "M", track.muted, col (c.now), hovered (Part::mute), true);
        if (track.lockState) // FL's locked state (Shift+click)
        {
            g.setColour (col (c.text));
            paintLockedLed (g, juce::Rectangle<float> (9.0f, 9.0f).withPosition ((float) l.mute.getRight() - 10.0f, (float) l.mute.getY() + 2.0f));
        }
        s.paintStripButton (g, l.solo.toFloat(), "S", t > 0 && track.solo, col (c.acc), hovered (Part::solo), t > 0);
        s.paintStripButton (g, l.arm.toFloat(), {}, engine.isInsertArmed (t), col (c.now), hovered (Part::arm), true);
        if (track.recordSafe)
        {
            g.setColour (col (c.text2));
            const auto at = l.arm.toFloat().withSizeKeepingCentre (10.0f, 10.0f);
            g.drawLine (at.getX(), at.getBottom(), at.getRight(), at.getY(), 1.2f);
        }
    }

    // the routing lane (only on a Mixer tall enough for it; otherwise the strip's menu routes)
    if (! routingShown())
        return;
    if (t == selected && t > 0 && ! track.lostSends.empty() && needs (routeArea (t)))
    {
        g.setColour (col (c.dim));
        g.drawRect (routeArea (t), 1);
        const auto& lost = track.lostSends;
        s.text (g, juce::String::fromUTF8 ("\xc3\x97 ") + (lost.size() == 1 ? lynx::utf8text::toJuce (lost[0].to) : juce::String ((int) lost.size())),
                x + w * 0.5f, (float) routeArea (t).getY() + 12.0f, col (c.dim), { 10.0f, 500, skin::Face::ui, skin::Align::centre, w - 12.0f });
    }
    if (selected > 0 && t != selected && selected < (int) song.mixer.size() && needs (routeArea (t).getUnion (sendArea (t))))
    {
        const auto r = routeArea (t).toFloat();
        const auto on = song.routes (selected, t);
        const auto arrow = juce::String::fromUTF8 ("\xe2\x86\x92 ");
        if (on || song.canRoute (selected, t))
        {
            s.paintButton (g, r, arrow + (t == 0 ? juce::String ("M") : juce::String (t)), { on, hovered (Part::route), false, true });
            if (on)
            {
                const auto area = sendArea (t).toFloat();
                s.paintKnob (g, area.getCentre(), 8.0f, engine.getAutomationDisplay().shown (AutomationTarget { AutomationTargetKind::mixerSend, selected, t },
                                                                                              faderPosition (song.routeLevel (selected, t))),
                             false, true);
                if (t > 0 && song.sendPre (selected, t))
                    s.text (g, tr ("PRE"), area.getCentreX() - 13.0f, area.getCentreY() + 3.0f, col (c.acc), { 8.0f, 700, skin::Face::ui, skin::Align::right });
            }
        }
        else if (t > 0 && song.routes (t, selected)) // this insert sends into the selected one
            s.text (g, arrow + juce::String (selected), r.getCentreX(), r.getCentreY() + 4.0f, col (c.m1), { 10.0f, 700, skin::Face::ui, skin::Align::centre });
    }
}

void MixerStrips::paintSkinVca (juce::Graphics& g, int i)
{
    const auto& s = *skin::active();
    const auto& c = s.col();
    const auto col = [] (std::uint32_t argb) { return juce::Colour (argb); };
    const auto& song = engine.getSong();
    const auto v = vcaStrip (i);
    const auto l = skinStrip (v);
    if (i >= (int) song.vcas.size() || ! g.clipRegionIntersects (l.strip.expanded (3)))
        return;
    const auto& vca = song.vcas[(std::size_t) i];
    const auto hovered = [this, v] (Part p) { return hoverTrack == v && hoverPart == p; };
    s.paintStrip (g, l, false, false, hoverTrack == v);
    s.paintStripPlate (g, l, col (vca.colour != 0 ? vca.colour : c.line2), "VCA", lynx::utf8text::toJuce (vca.name), false, vca.muted, 0);
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto half = l.meter.getWidth() / 2;
        s.paintStripMeter (g, l.meter.withX (l.meter.getX() + ch * half).withWidth (half).toFloat(), 0.0f, 0.0f, 0.0f, 0.0f, false, false, false);
    }
    if (! cachePainting)
        paintVcaMeter (g, i);
    const auto level = vcaShownLevel (i);
    s.paintStripFader (g, l.fader.toFloat(), level, hovered (Part::fader) || dragVca == i ? col (c.led) : juce::Colour(), vca.muted);
    s.text (g, minusSigns (faderToDb (level)), (float) l.strip.getX() + 8.0f, (float) l.strip.getBottom() - 27.0f, col (c.text), { 11.5f, 600 });
    const auto reach = mixerops::vcaReach (song, i);
    const auto soloed = ! reach.empty() && std::all_of (reach.begin(), reach.end(), [&song] (int t) {
        return t > 0 && t < (int) song.mixer.size() && song.mixer[(std::size_t) t].solo;
    });
    s.paintStripButton (g, l.mute.toFloat(), "M", vca.muted, col (c.now), hovered (Part::mute), true);
    s.paintStripButton (g, l.solo.toFloat(), "S", soloed, col (c.acc), hovered (Part::solo), true);
}

void MixerStrips::paintSkin (juce::Graphics& g)
{
    const auto& s = *skin::active();
    const auto& c = s.col();
    const auto col = [] (std::uint32_t argb) { return juce::Colour (argb); };
    const auto& song = engine.getSong();
    const auto tracks = (int) song.mixer.size();
    const auto clip = g.getClipBounds();
    g.fillAll (col (c.panel));
    if (layoutSpaced != (spacersShown() && spacers::mixer::any (song)))
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MixerStrips> (this)] {
            if (safe != nullptr)
            {
                safe->updateSize();
                safe->repaint();
            }
        });

    const auto paintDividers = [&] (MixerDock dock) {
        const auto shift = pinOffset (dock);
        g.setColour (col (c.line2));
        for (auto [lx, d] : separatorLines)
            if (d == dock)
                g.fillRect (lx + shift, 4, 2, laneTop() - 8);
        g.setColour (col (c.line));
        for (auto [gx, d] : dockGaps)
            if (d == dock)
                g.fillRect (gx + shift - 3, 0, 6, getHeight());
        for (auto [bx, d] : spacerBands)
            if (d == dock)
                g.fillRect (bx + shift, 0, spacers::mixer::gapWidth, laneTop());
    };

    for (auto pass : { MixerDock::middle, MixerDock::left, MixerDock::right })
    {
        if (pass == MixerDock::middle)
        {
            if (tracks < maxMixerTracks)
            {
                const auto add = skinAddBox().toFloat();
                s.paintButton (g, add, {}, { false, hoverPart == Part::add, false, true });
                g.setColour (col (c.btnT));
                g.fillRect (add.withSizeKeepingCentre (12.0f, 2.0f));
                g.fillRect (add.withSizeKeepingCentre (2.0f, 12.0f));
            }
        }
        else if (const auto shift = pinOffset (pass); shift != 0) // a pinned block hides what scrolls under it
        {
            const auto d = (int) pass;
            g.setColour (col (c.panel));
            g.fillRect (blockStart[d] + shift, 0, blockEnd[d] - blockStart[d], getHeight());
        }

        for (int t = 0; t < tracks; ++t)
        {
            if (song.mixer[(std::size_t) t].dock != pass || isHidden (t))
                continue;
            const auto x = stripX (t);
            if (x > clip.getRight() || x + stripWidthOf (t) < clip.getX())
                continue;
            if (isFoldTab (t))
                paintFoldTab (g, t);
            else
                paintSkinStrip (g, t);
        }
        if (pass == dockOf (0))
        {
            for (int i = 0; i < (int) vcaXs.size(); ++i)
                paintSkinVca (g, i);
            if (loudnessOn() && g.clipRegionIntersects (loudnessArea().expanded (3)))
            {
                paintLoudnessPanel (g);
                if (! cachePainting)
                    paintLoudnessValues (g);
            }
            if (showPhase && g.clipRegionIntersects (phaseArea().expanded (3)))
            {
                paintPhasePanel (g);
                if (! cachePainting)
                    paintPhaseValues (g);
            }
            if (bedX != hiddenX && g.clipRegionIntersects (bedArea().expanded (3)))
            {
                paintBedPanel (g);
                if (! cachePainting)
                    paintBedValues (g);
            }
        }
        paintDividers (pass);
    }
    if (routingShown())
        paintRouting (g);
}

// What the strips had and the mock-up's don't: in the strip's right-click menu under a drawn theme
void MixerStrips::addSkinMenuItems (juce::PopupMenu& menu, int t)
{
    const auto& song = engine.getSong();
    menu.addSeparator();
    if (selected > 0 && selected < (int) song.mixer.size() && selected != t && (song.routes (selected, t) || song.canRoute (selected, t)))
    {
        auto route = buildSendMenu (t);
        if (song.routes (selected, t))
        {
            route.addSeparator();
            const auto spec = specFor (Part::send, t);
            route.addSectionHeader (spec.name + ": " + spec.text (valueOf (Part::send, t)));
            ui::addValueItems (route, *this, &engine, spec, valueOf (Part::send, t), [this, t] (double v) { setValue (Part::send, t, v); });
        }
        menu.addSubMenu (tr ("Send from \"{0}\" to this track", { lynx::utf8text::toJuce (song.mixer[(std::size_t) selected].name) }), route);
    }
    menu.addItem (tr ("Enable effect slots"), ! song.mixer[(std::size_t) t].effects.empty(), mixerops::effectsOn (song, t),
                  [this, t] { toggleEffectSlots (t); });
    menu.addItem (tr ("View editors"), ! song.mixer[(std::size_t) t].effects.empty(), false, [this, t] { insertActions (t).toggleAllWindows(); });
    if (mixerops::currentTrack (song) <= 0) // FL's Current track (it has no strip here until it exists)
        menu.addItem (tr ("Current track"), [this] { selectCurrent(); });
}

void MixerStrips::toggleEffectSlots (int t)
{
    if (t < 0 || t >= (int) engine.getSong().mixer.size() || engine.getSong().mixer[(std::size_t) t].effects.empty())
        return;
    const auto on = ! mixerops::effectsOn (engine.getSong(), t);
    engine.editSong (undonames::Action::effectsSwitch, [t, on] (Song& song) { mixerops::setEffectsOn (song, t, on); });
    repaint();
}

int MixerStrips::usedInserts() const
{
    const auto& song = engine.getSong();
    int used = 0;
    for (int t = 1; t < (int) song.mixer.size(); ++t)
        if (song.insertInUse (t))
            ++used;
    return used;
}

bool MixerStrips::selectedEffectsPlay() const
{
    const auto& song = engine.getSong();
    return selected >= 0 && selected < (int) song.mixer.size() && ! song.mixer[(std::size_t) selected].effects.empty()
           && mixerops::effectsOn (song, selected);
}

void MixerStrips::titleEffectsPressed (bool editors)
{
    if (selected < 0 || selected >= (int) engine.getSong().mixer.size())
        return;
    if (editors)
        insertActions (selected).toggleAllWindows();
    else
        toggleEffectSlots (selected);
}
