// The saved window settings (see example 10 for the explanation).
// One "key=value" per line. Missing or broken values give the defaults.
#pragma once

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace app {

struct Settings {
    bool dark = false;
    std::string theme = "blue"; // id of the colour theme, see common/themes.hpp
    int width = 900;
    int height = 600;
    int sidebar_width = 280;
};

inline std::string to_text(const Settings& settings)
{
    // std::format ignores the locale of the program: no thousands separators.
    return std::format("dark={}\ntheme={}\nwidth={}\nheight={}\nsidebar_width={}\n", settings.dark ? 1 : 0,
                       settings.theme, settings.width, settings.height, settings.sidebar_width);
}

inline Settings from_text(std::string_view text)
{
    auto number = [](std::string_view value, int fallback) {
        int result = fallback;
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        return (parsed.ec == std::errc() && parsed.ptr == value.data() + value.size()) ? result : fallback;
    };

    Settings settings;
    std::istringstream in{std::string(text)};
    std::string line;
    while (std::getline(in, line)) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        if (key == "dark") {
            settings.dark = value == "1";
        } else if (key == "theme") {
            settings.theme = value;
        } else if (key == "width") {
            settings.width = number(value, settings.width);
        } else if (key == "height") {
            settings.height = number(value, settings.height);
        } else if (key == "sidebar_width") {
            settings.sidebar_width = number(value, settings.sidebar_width);
        }
    }
    settings.width = std::clamp(settings.width, 400, 4000);
    settings.height = std::clamp(settings.height, 300, 4000);
    settings.sidebar_width = std::clamp(settings.sidebar_width, 160, 800);
    return settings;
}

inline bool save(const Settings& settings, const std::filesystem::path& path)
{
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) {
        return false;
    }
    std::ofstream file(path, std::ios::trunc);
    file << to_text(settings);
    return static_cast<bool>(file);
}

inline Settings load(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        return Settings{};
    }
    std::ostringstream content;
    content << file.rdbuf();
    return from_text(content.str());
}

} // namespace app
