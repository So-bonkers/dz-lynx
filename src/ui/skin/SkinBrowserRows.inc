// FileTree's rows under a drawn theme (the mock-up's browser()). Included inside BrowserComponent::FileTree: the rows,
// their height, their star and Analyse boxes and every hit area are the list's own.

    std::unique_ptr<RowWaves> waves; // made on the first paint under a drawn theme: LYNX's look reads no waveforms

    void forgetWaves() // the folders are read again: a file may have changed under its name
    {
        if (waves != nullptr)
            waves->clear();
    }

    bool showsWave (const Node& n) const
    {
        return ! n.folder && n.file != juce::File() && ! n.missing && n.thumbPart < 0 && isAudio (n.file);
    }

    // asks for the waveforms of the rows on screen (not only of those this paint covers)
    void wantVisibleWaves()
    {
        auto top = 0, height = getHeight();
        if (const auto* view = findParentComponentOfClass<juce::Viewport>())
            top = view->getViewPositionY(), height = view->getViewHeight();
        juce::StringArray paths;
        const auto first = juce::jmax (0, top / rowHeight), last = juce::jmin ((int) rows.size() - 1, (top + height) / rowHeight);
        for (int i = first; i <= last; ++i)
            if (showsWave (*rows[(std::size_t) i]))
                paths.add (rows[(std::size_t) i]->file.getFullPathName());
        waves->want (paths);
    }

    void paintSkin (juce::Graphics& g, const skin::Skin& s)
    {
        const auto colour = [] (std::uint32_t c) { return juce::Colour (c); };
        const auto& c = s.col();
        if (waves == nullptr)
            waves = std::make_unique<RowWaves> ([this] { repaint(); });
        wantVisibleWaves();

        g.fillAll (colour (c.panel));
        const auto clip = g.getClipBounds();
        const auto first = juce::jmax (0, clip.getY() / rowHeight), last = juce::jmin ((int) rows.size() - 1, clip.getBottom() / rowHeight);
        const auto previewing = browser.isPreviewPlaying() ? browser.previewedFile : juce::File();
        const auto loopRows = ! flat && browser.showsLoopRowInfo();

        for (int i = first; i <= last; ++i)
        {
            const auto& n = *rows[(std::size_t) i];
            const auto r = juce::Rectangle<int> (0, i * rowHeight, getWidth(), rowHeight);
            const auto y = (float) r.getY();
            const auto baseline = y + 15.5f;
            if (n.thumbPart >= 0 && n.thumbOwner != nullptr) // a line of the entry's picture
            {
                const auto& pic = n.thumbOwner->thumb;
                const auto top = r.getY() - n.thumbPart * rowHeight + 2;
                const auto h = (float) thumbHeight, w = juce::jmin ((float) thumbMaxWidth, h * (float) pic.getWidth() / (float) juce::jmax (1, pic.getHeight()));
                const juce::Graphics::ScopedSaveState keep (g);
                g.reduceClipRegion (r);
                g.drawImage (pic, juce::Rectangle<float> ((float) (10 + n.thumbOwner->depth * 14 + 35), (float) top, w, h), juce::RectanglePlacement::centred);
                continue;
            }

            const auto isSelected = i == selected;
            const auto box = juce::Rectangle<float> (4.0f, y, (float) r.getWidth() - 4.0f, (float) rowHeight);
            if (isSelected || isMarked (n))
            {
                g.setColour (colour (c.acc).withAlpha (isSelected ? 1.0f : 0.55f));
                g.fillRect (box);
            }
            else if (i == hovered)
            {
                g.setColour (colour (c.selRow));
                g.fillRect (box);
            }
            const auto lit = isSelected || isMarked (n);
            const auto ink = colour (lit ? c.onAcc : c.text);
            const auto soft = colour (lit ? c.onAcc : c.text2);

            const auto playing = ! n.folder && n.file != juce::File() && n.file == previewing;
            const auto hasColour = ! n.colour.isTransparent();
            const auto wave = showsWave (n);
            // a file directly in a folder of the first level starts at the list's edge, as in the mock-up
            const auto depth = flat ? 0 : wave ? juce::jmax (0, n.depth - 1) : n.depth;
            const auto x = 10.0f + (float) depth * 14.0f;
            auto right = (float) getWidth() - 10.0f;

            // the star, the Analyse button and the collections' squares at the row's end
            const auto rowItem = itemOf (n);
            const auto starred = ! rowItem.empty() && BrowserComponent::collectionStore().has (rowItem, 0);
            if (! rowItem.empty() && (starred || i == hovered))
            {
                const auto overStar = i == hovered && starBox (i).contains (getMouseXYRelative());
                browsertabicons::drawRowStar (g, starBox (i).toFloat().withSizeKeepingCentre (12.0f, 12.0f), starred,
                                              lit ? colour (c.onAcc) : colour (starred || overStar ? c.acc : c.text2));
                right = (float) starBox (i).getX() - 3.0f;
            }
            if (const auto chip = analyseBox (i); ! chip.isEmpty())
            {
                s.paintButton (g, chip.toFloat(), tr ("Analyze"), { false, i == hovered && chip.contains (getMouseXYRelative()) });
                right = (float) chip.getX() - 4.0f;
            }
            if (! rowItem.empty())
                if (const auto bits = (std::uint8_t) (BrowserComponent::collectionStore().mask (rowItem) & 0x7e); bits != 0)
                {
                    for (int k = collections::count - 1; k >= 0; --k)
                        if ((bits >> k & 1) != 0)
                        {
                            g.setColour (BrowserComponent::collectionColour (k));
                            g.fillRect (right - 7.0f, y + 8.0f, 7.0f, 7.0f);
                            right -= 9.0f;
                        }
                    right -= 3.0f;
                }

            auto name = n.label.isNotEmpty() ? n.label : n.folder || ! isAudio (n.file) ? n.file.getFileName() : n.file.getFileNameWithoutExtension();
            const auto open = n.folder && n.expanded;
            const auto weight = open || n.current || lit ? 700 : 600; // (the mock-up's 520 / 650)
            auto nameX = x + 35.0f;
            auto nameColour = open ? colour (lit ? c.onAcc : c.link) : ink;

            if (n.folder)
                s.paintBrowserBranch (g, x, y + 4.0f, n.expanded);

            if (wave)
            {
                nameX = x + 46.0f;
                if (const auto found = waves->find (n.file.getFullPathName()); found != nullptr && found->seconds > 0.0)
                {
                    s.paintRowWave (g, x + 2.0f, y + 11.5f, found->peaks.data(), rowWaveColumns,
                                    lit ? colour (c.onAcc) : playing ? colour (c.text) : colour (c.wave));
                    const auto length = rowLength (found->seconds);
                    s.text (g, length, right, baseline, soft, { 12.0f, 500, skin::Face::ui, skin::Align::right });
                    right -= s.textWidth (length, { 12.0f, 500 }) + 8.0f;
                }
            }
            else
            {
                const juce::Rectangle<float> iconArea (x + 13.0f, y + 3.0f, 16.0f, 16.0f);
                const auto icon = n.icon != Icon::none ? n.icon : iconFor (n.file, n.folder);
                // the mock-up's own drawings of the first rows, where LYNX has a folder or another shape
                const auto* named = n.kind == Kind::recent                                                ? "project_open_recent.svg"
                                    : n.kind == Kind::plugins && n.depth == 0                              ? "plugins.svg"
                                    : n.folder && n.depth == 0 && n.label == tr ("Plugin presets")         ? "preset_file.svg"
                                                                                                           : nullptr;
                if (named != nullptr && ! lit && s.namedIcon (g, named, iconArea, skin::Surface::panel))
                {
                }
                else if (n.kind == Kind::collection)
                {
                    g.setColour (n.colour);
                    g.fillRect (iconArea.reduced (3.0f));
                }
                else if (n.missing || playing || lit)
                    s.tintedIcon (g, icon, iconArea, n.missing ? colour (c.now) : lit ? colour (c.onAcc) : colour (c.acc));
                else if (! s.icon (g, icon, iconArea, skin::Surface::panel))
                    icons::draw (g, icon, iconArea, soft);
            }

            // what stands at the right end: a count, a similar sample's share or a search result's folder, a loop's facts
            auto detail = n.detail;
            const auto count = detail.isNotEmpty() && detail.containsOnly ("0123456789 ,.%");
            if (count)
            {
                s.text (g, detail, right, baseline, soft, { 12.0f, 500, skin::Face::ui, skin::Align::right });
                right -= s.textWidth (detail, { 12.0f, 500 }) + 8.0f;
                detail.clear();
            }
            const auto side = [&] (const juce::String& words) {
                const auto room = juce::jmin ((right - nameX) * 0.45f, s.textWidth (words, { 11.0f, 500 }) + 1.0f);
                if (room < 24.0f)
                    return;
                s.text (g, words, right, baseline, soft, { 11.0f, 500, skin::Face::ui, skin::Align::right, room });
                right -= room + 8.0f;
            };
            if (flat && n.kind == Kind::file && ! count)
                if (const auto where = n.file.getParentDirectory().getRelativePathFrom (baseOf (n.file)); where != ".")
                    side (where);
            if (n.loopText.isNotEmpty() && loopRows)
                side (n.loopText);

            const auto width = right - nameX;
            const auto font = s.font (13.0f, weight);
            if (juce::GlyphArrangement::getStringWidth (font, name) > width && width > 0.0f)
                name = theme::fitMiddle (name, font, width); // start and end stay: "Kick ..01" and "Kick ..02" differ
            if (n.kind == Kind::item && hasColour && n.item.kind == projectcontents::Kind::pattern && ! lit)
                nameColour = readable (n.colour);
            if (n.missing)
                nameColour = colour (c.now);
            if (n.kind == Kind::item && n.history && ! n.current && n.item.index > browser.engine.getHistoryPosition())
                nameColour = colour (c.dim);
            s.text (g, name, nameX, baseline, nameColour, { 13.0f, weight, skin::Face::ui, skin::Align::left, juce::jmax (1.0f, width) });

            if (detail.isNotEmpty())
            {
                const auto at = nameX + s.textWidth (name, { 13.0f, weight }) + 6.0f;
                if (at + 12.0f < right)
                    s.text (g, "(" + detail + ")", at, baseline, n.missing ? colour (c.now) : soft,
                            { 11.0f, 500, skin::Face::ui, skin::Align::left, right - at });
            }
        }

        if (juce::isPositiveAndBelow (dropRow, (int) rows.size()))
        {
            g.setColour (colour (c.acc));
            g.drawRect (juce::Rectangle<int> (0, dropRow * rowHeight, getWidth(), rowHeight), 2);
        }
        if (rows.empty() && status.isNotEmpty())
        {
            g.setColour (colour (c.text2));
            g.setFont (s.font (13.0f));
            g.drawFittedText (status, getLocalBounds().reduced (10).withHeight (60), juce::Justification::centredTop, 3);
        }
    }
