#pragma once

namespace lynx::skin
{
// A widget a drawn theme paints in its own way: the main window sets `skinned` while it lays the widget out for the
// theme's screen, and the widget's paint() then calls its paintSkinned() (ui/skin/SkinWidgets.cpp).
struct SkinPart
{
    bool skinned = false;
};
} // namespace lynx::skin
