// Saving and loading of the settings. No GTK code here, so it can be tested
// without a window (see settings_test.cpp).
//
// The file is plain text with one "key=value" per line:
//   dark=1
//   text_size=20
//   greeting=Hello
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
    int text_size = 20;
    std::string greeting = "Hello, world!";
    int width = 420;
    int height = 360;
};

inline constexpr int min_text_size = 8;
inline constexpr int max_text_size = 48;

inline std::string to_text(const Settings& settings)
{
    // A line break in the greeting would break the format, so it becomes a space.
    std::string greeting = settings.greeting;
    std::ranges::replace(greeting, '\n', ' ');
    std::ranges::replace(greeting, '\r', ' ');

    // std::format ignores the locale of the program, so a number never gets
    // a thousands separator (glibmm sets the locale of a GTK program).
    return std::format("dark={}\ntext_size={}\ngreeting={}\nwidth={}\nheight={}\n",
                       settings.dark ? 1 : 0, settings.text_size, greeting, settings.width,
                       settings.height);
}

namespace detail {
// Reads a whole number. Returns the fallback when the text is not a number.
inline int to_int(std::string_view text, int fallback)
{
    int value = fallback;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return (result.ec == std::errc() && result.ptr == text.data() + text.size()) ? value : fallback;
}
} // namespace detail

// Unknown keys and broken lines are ignored. Numbers that are not valid
// keep their default value. The text size is kept in the allowed range.
inline Settings from_text(std::string_view text)
{
    Settings settings;
    std::istringstream in{std::string(text)};
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);

        if (key == "dark") {
            settings.dark = value == "1";
        } else if (key == "text_size") {
            settings.text_size = detail::to_int(value, settings.text_size);
        } else if (key == "greeting") {
            settings.greeting = value;
        } else if (key == "width") {
            settings.width = detail::to_int(value, settings.width);
        } else if (key == "height") {
            settings.height = detail::to_int(value, settings.height);
        }
    }
    settings.text_size = std::clamp(settings.text_size, min_text_size, max_text_size);
    settings.width = std::clamp(settings.width, 200, 4000);
    settings.height = std::clamp(settings.height, 200, 4000);
    return settings;
}

// Writes the settings and creates the folder if needed. Returns false on error.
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

// A missing or unreadable file gives the default settings.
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
