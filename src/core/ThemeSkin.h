#pragma once

#include <array>
#include <string>
#include <vector>

#include "core/ThemePalette.h"

// DhunZilla's drawn themes ("skins"): a theme whose look is more than LYNX's two colours. This is the pure data part (no
// JUCE): one table per skin with every colour of the approved mock-up (mockups-v2/tokens.json, the same names). The
// drawing is ui/skin/. A theme names its skin in themes::Spec::skin; a theme without one is drawn as LYNX draws it.
// Adding a skin: one SkinData in ThemeSkin.cpp, one class in ui/skin/ (docs: ajrakh-notes/RECIPE.md).
namespace lynx::themes
{
// ARGB values, named as the mock-up names them (SPEC.md "Common token names")
struct SkinColours
{
    std::uint32_t bg, panel, panel2, line, line2, text, text2, dim;       // surfaces and text
    std::uint32_t acc, onAcc, now, onMute;                               // active; playhead and recording
    std::uint32_t head, headT, headT2, link;                             // panel title bars
    std::uint32_t field, fline, btn, bline, btnT;                        // text fields and buttons
    std::uint32_t gl, gl1, gl1b, gl2, rul, rulT, rulT2;                  // playlist window and ruler
    std::uint32_t selRow, step1, step2, led, ledOff;                     // rack
    std::uint32_t rowW, rowB, pg1, pg2, pg3, ghost, note, noteD, noteT, velBg; // piano roll
    std::uint32_t kw, kb, kl, kt;                                        // piano keys
    std::uint32_t mbg, m1, m2, m3;                                       // meters
    std::uint32_t cap, capL, me, slot, wave, glWave;                     // faders, chat, waveforms
};

// The five colour roles of the icon set (ICONS.md), per surface an icon sits on
struct SkinIconRoles
{
    std::uint32_t ink, soft, now, sound, mark;
};

struct SkinData
{
    const char* id;   // "ajrakh": themes::Spec::skin and the .lynxtheme key "skin"
    const char* name; // the preset's name
    SkinColours c;
    SkinIconRoles panel, head, on; // icons on a panel / field, on a title bar, on a lit button
    std::array<std::uint32_t, 8> tracks; // the mock-up's track colours (kit, dholki, bass, harm, bansuri, voice, strings, tanpura)
};

const std::vector<SkinData>& skins();
const SkinData* findSkin (const std::string& id); // nullptr: none (LYNX's own look)
// The palette of ui/Theme.h from a skin's colours (instead of derivePalette)
Palette skinPalette (const SkinData& skin);
// The preset of each skin, in skins() order. Kept apart from builtInThemes(): those are pure recolours.
const std::vector<Spec>& skinThemes();
// What a new profile starts with
Spec newProfileTheme();
} // namespace lynx::themes
