// DhunZilla's drawn themes (core/ThemeSkin.h).
TEST (skin_themes_leave_lynx_themes_alone)
{
    using namespace lynx::themes;
    CHECK (findSkin ("") == nullptr);
    CHECK (findSkin ("no such skin") == nullptr);
    for (const auto& t : builtInThemes())
        CHECK (t.skin.empty());

    CHECK (skins().size() == skinThemes().size());
    for (std::size_t i = 0; i < skins().size(); ++i)
    {
        const auto& spec = skinThemes()[i];
        const auto* skin = findSkin (spec.skin);
        CHECK (skin == &skins()[i]);
        CHECK (skin != nullptr && spec.name == skin->name);
        CHECK (! spec.isDefaultLook()); // a skin is never taken for LYNX's own look, whatever its two colours
    }
    CHECK (newProfileTheme().skin == "ajrakh");
}
