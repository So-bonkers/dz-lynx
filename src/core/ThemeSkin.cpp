#include "core/ThemeSkin.h"

namespace lynx::themes
{
const std::vector<SkinData>& skins()
{
    static const std::vector<SkinData> all {
        // Ajrakh: indigo and madder block print (mockups-v2/src/skin-3-ajrakh.js)
        { "ajrakh", "Ajrakh",
          { 0xff0d1733, 0xff142247, 0xff1e3162, 0xff050b1c, 0xff35508f, 0xfff3ead6, 0xffb5c0dc, 0xff6e82b4,
            0xffe3a53b, 0xff1a1206, 0xfff0553c, 0xff1a0705,
            0xff7f2129, 0xfffbf2de, 0xfff0cfbb, 0xfff0bd62,
            0xff0a1229, 0xff46619f, 0xff243a72, 0xff5b76b4, 0xfff3ead6,
            0xff0c1631, 0xff111e40, 0xff15244b, 0xff2c4379, 0xff091026, 0xfffbf2de, 0xffa9b7d9,
            0xff2a3c74, 0xff22376d, 0xff4f2338, 0xffffd27a, 0xff33406a,
            0xff172850, 0xff101d3d, 0xff1f3363, 0xff304b89, 0xff6d86c0, 0xff5c74b0, 0xffe8ad45, 0xff7d2a1c, 0xff1d1206, 0xff0c1631,
            0xfff3ead6, 0xff1a1420, 0xffb9a98a, 0xff3a2a24,
            0xff1a2a55, 0xff8fb0e8, 0xfff3ead6, 0xfff0553c,
            0xffb07a42, 0xff3b2210, 0xff7f2129, 0xff060c1e, 0xffe8ad45, 0xffe8ad45 },
          { 0xfff3ead6, 0xff8095c8, 0xffff7058, 0xff6fd0c4, 0xfff0bd62 },
          { 0xfffbf2de, 0xffd39a8c, 0xffffb49f, 0xffbfe6d6, 0xffffd27a },
          { 0xff1a1206, 0xff795315, 0xff9c1f0c, 0xff0c5048, 0xff7f2129 },
          { 0xffe9dfc6, 0xffe3a53b, 0xffd9674a, 0xff6fa3e6, 0xfff0bd62, 0xffe58f9b, 0xff5cb7b0, 0xffa9b46a } },
    };
    return all;
}

const SkinData* findSkin (const std::string& id)
{
    for (const auto& s : skins())
        if (id == s.id)
            return &s;
    return nullptr;
}

Palette skinPalette (const SkinData& s)
{
    const auto& c = s.c;
    Palette p = defaultPalette();
    p.bg0 = c.gl;      p.bg1 = c.bg;      p.bg2 = c.panel;   p.bg3 = c.panel2;
    p.bg4 = c.btn;     p.bg5 = c.selRow;  p.bg6 = c.line2;
    p.border = c.line; p.borderStrong = c.line2;
    p.textPrimary = c.text; p.textSecondary = c.text2; p.textDisabled = c.dim;
    p.accent = c.acc;
    p.accentHover = mix (c.acc, 0xffffffff, 0.22);
    p.accentPressed = mix (c.acc, 0xff000000, 0.18);
    p.accentMuted = mix (c.bg, c.acc, 0.34);
    p.onAccent = c.onAcc;
    p.selectionFill = (c.acc & 0x00ffffffu) | 0x2e000000u;
    p.knobArc = c.led; p.knobTrack = c.ledOff;
    p.stepOff = c.step1; p.stepOffAlt = c.step2; p.stepNote = mix (c.acc, 0xffffffff, 0.55);
    p.gridBar = c.pg3; p.gridBeat = c.pg2; p.gridStep = c.pg1;
    p.keyBlack = c.kb; p.rowWhite = c.rowW; p.rowBlack = c.rowB;
    p.noteSoft = mix (c.note, 0xff8a5a34, 0.6); p.noteHard = c.note; p.noteMuted = mix (c.note, c.rowW, 0.65);
    p.ledOff = c.ledOff;
    p.outline = c.bline;
    return p;
}

const std::vector<Spec>& skinThemes()
{
    static const std::vector<Spec> all = [] {
        std::vector<Spec> themes;
        for (const auto& s : skins())
        {
            Spec t;
            t.name = s.name;
            t.skin = s.id;
            t.accent = s.c.acc;
            t.background = s.c.bg;
            t.tracksFromAccent = false;
            themes.push_back (t);
        }
        return themes;
    }();
    return all;
}

Spec newProfileTheme()
{
    return skinThemes().front();
}
} // namespace lynx::themes
