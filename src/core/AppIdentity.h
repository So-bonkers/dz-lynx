#pragma once

#include <string>
#include <string_view>

namespace lynx::appidentity
{
inline constexpr std::string_view name = "DhunZilla";
inline constexpr std::string_view basedOn = "DhunZilla is based on LYNX SHARE (AGPL-3.0)";

inline std::string windowTitle (std::string_view version, std::string_view projectName = {})
{
    std::string title (name);
    if (! version.empty())
    {
        title += " ";
        title.append (version.data(), version.size());
    }
    if (! projectName.empty())
    {
        title += " - ";
        title.append (projectName.data(), projectName.size());
    }
    return title;
}
} // namespace lynx::appidentity
