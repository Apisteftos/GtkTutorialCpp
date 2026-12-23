// The list of colour themes and the code that turns one theme into CSS.
// There is no GTK code in this file, so a test can check every theme
// without opening a window (see 07_css_and_themes/themes_test.cpp).
//
// A theme has an accent colour. A theme with a palette also has its own
// background, surface (cards, entries, menus) and text colour.
#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace tutorial {

struct Theme {
    std::string_view id;
    std::string_view name;
    std::string_view accent;
    bool has_palette;
    bool dark; // only used when has_palette is true
    std::string_view background;
    std::string_view surface;
    std::string_view text;
};

// The first three themes only change the accent colour and follow the
// light and dark switch. The others bring their own colours.
inline constexpr std::array<Theme, 14> themes{{
    {"blue", "Blue", "#2563eb", false, false, "", "", ""},
    {"violet", "Violet", "#7c3aed", false, false, "", "", ""},
    {"green", "Green", "#15803d", false, false, "", "", ""},
    {"dracula", "Dracula", "#bd93f9", true, true, "#282a36", "#343746", "#f8f8f2"},
    {"nord", "Nord", "#88c0d0", true, true, "#2e3440", "#3b4252", "#eceff4"},
    {"tokyo-night", "Tokyo Night", "#7aa2f7", true, true, "#1a1b26", "#24283b", "#c0caf5"},
    {"catppuccin-mocha", "Catppuccin Mocha", "#cba6f7", true, true, "#1e1e2e", "#313244", "#cdd6f4"},
    {"catppuccin-latte", "Catppuccin Latte", "#8839ef", true, false, "#eff1f5", "#e6e9ef", "#4c4f69"},
    {"gruvbox-dark", "Gruvbox Dark", "#d79921", true, true, "#282828", "#3c3836", "#ebdbb2"},
    {"solarized-light", "Solarized Light", "#268bd2", true, false, "#fdf6e3", "#eee8d5", "#475b62"},
    {"one-dark", "One Dark", "#61afef", true, true, "#282c34", "#333842", "#abb2bf"},
    {"rose-pine", "Rose Pine", "#eb6f92", true, true, "#191724", "#26233a", "#e0def4"},
    {"github-dark", "GitHub Dark", "#58a6ff", true, true, "#0d1117", "#161b22", "#e6edf3"},
    {"everforest-dark", "Everforest Dark", "#a7c080", true, true, "#2d353b", "#343f44", "#d3c6aa"},
}};

inline const Theme& default_theme()
{
    return themes[0];
}

inline const Theme* find_theme(std::string_view id)
{
    const auto found = std::ranges::find(themes, id, &Theme::id);
    return found == themes.end() ? nullptr : &*found;
}

// --- Colour helpers ---

struct Rgb {
    int red = 0;
    int green = 0;
    int blue = 0;
};

// Reads "#rrggbb". Anything else gives no value.
inline std::optional<Rgb> parse_hex(std::string_view text)
{
    if (text.size() != 7 || text[0] != '#') {
        return std::nullopt;
    }
    std::uint32_t value = 0;
    const auto result = std::from_chars(text.data() + 1, text.data() + text.size(), value, 16);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) {
        return std::nullopt;
    }
    return Rgb{static_cast<int>((value >> 16) & 0xff), static_cast<int>((value >> 8) & 0xff),
               static_cast<int>(value & 0xff)};
}

inline std::string to_hex(const Rgb& color)
{
    return std::format("#{:02x}{:02x}{:02x}", color.red, color.green, color.blue);
}

// Mixes two colours. amount 0 gives "from", amount 1 gives "to".
inline Rgb mix(const Rgb& from, const Rgb& to, double amount)
{
    auto part = [amount](int a, int b) { return static_cast<int>(std::lround(a + (b - a) * amount)); };
    return {part(from.red, to.red), part(from.green, to.green), part(from.blue, to.blue)};
}

// Relative luminance as defined by WCAG 2: 0 is black, 1 is white.
inline double luminance(const Rgb& color)
{
    auto channel = [](int value) {
        const double v = value / 255.0;
        return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.red) + 0.7152 * channel(color.green) + 0.0722 * channel(color.blue);
}

// Contrast ratio from 1 (same colour) to 21 (black on white).
inline double contrast(const Rgb& a, const Rgb& b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

// The text colour on top of the accent colour: white or near black,
// whichever is easier to read.
inline Rgb on_accent(const Rgb& accent)
{
    const Rgb white{255, 255, 255};
    const Rgb dark{17, 24, 39};
    return contrast(accent, white) >= contrast(accent, dark) ? white : dark;
}

// --- CSS ---

namespace detail {

inline void replace_all(std::string& text, std::string_view from, std::string_view to)
{
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
}

} // namespace detail

// Fills the placeholders of common/style.css for one theme.
// The part between "palette:begin" and "palette:end" is only kept for
// themes with a palette.
inline std::string make_css(const Theme& theme, std::string_view style_template)
{
    std::string css{style_template};

    constexpr std::string_view begin = "/* palette:begin */";
    constexpr std::string_view end = "/* palette:end */";
    const auto first = css.find(begin);
    const auto last = css.find(end);
    if (first != std::string::npos && last != std::string::npos && first < last) {
        if (theme.has_palette) {
            css.erase(last, end.size());
            css.erase(first, begin.size());
        } else {
            css.erase(first, last + end.size() - first);
        }
    }

    const Rgb accent = parse_hex(theme.accent).value_or(Rgb{37, 99, 235});
    const Rgb black{0, 0, 0};
    detail::replace_all(css, "@accent@", to_hex(accent));
    detail::replace_all(css, "@accent_hover@", to_hex(mix(accent, black, 0.15)));
    detail::replace_all(css, "@accent_active@", to_hex(mix(accent, black, 0.28)));
    detail::replace_all(css, "@on_accent@", to_hex(on_accent(accent)));
    if (theme.has_palette) {
        detail::replace_all(css, "@background@", theme.background);
        detail::replace_all(css, "@surface@", theme.surface);
        detail::replace_all(css, "@text@", theme.text);
    }
    return css;
}

} // namespace tutorial
