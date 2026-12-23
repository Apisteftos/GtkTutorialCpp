// Checks every colour theme without opening a window:
// valid colours, readable text, and a style sheet without open placeholders.

#include <print>
#include <set>
#include <string>

#include "style_css.hpp"
#include "themes.hpp"

namespace {

int failures = 0;

void expect(const std::string& what, bool ok)
{
    if (!ok) {
        std::println(stderr, "FAILED: {}", what);
        ++failures;
    }
}

} // namespace

int main()
{
    std::set<std::string_view> ids;
    for (const tutorial::Theme& theme : tutorial::themes) {
        const std::string name{theme.name};
        expect(name + ": unique id", ids.insert(theme.id).second);

        const auto accent = tutorial::parse_hex(theme.accent);
        expect(name + ": accent is a valid colour", accent.has_value());
        if (!accent) {
            continue;
        }

        // Text on a button with the accent colour.
        expect(name + ": text on the accent colour is readable",
               tutorial::contrast(*accent, tutorial::on_accent(*accent)) >= 4.5);

        const std::string css = tutorial::make_css(theme, tutorial::style_css);
        expect(name + ": no placeholder is left in the CSS", css.find('@') == std::string::npos);
        expect(name + ": no marker is left in the CSS", css.find("palette:") == std::string::npos);
        expect(name + ": the accent colour is in the CSS", css.find(theme.accent) != std::string::npos);
        expect(name + ": the palette rules match the theme",
               theme.has_palette == (css.find(theme.background) != std::string::npos && !theme.background.empty()));

        if (!theme.has_palette) {
            continue;
        }
        const auto background = tutorial::parse_hex(theme.background);
        const auto surface = tutorial::parse_hex(theme.surface);
        const auto text = tutorial::parse_hex(theme.text);
        expect(name + ": palette colours are valid", background && surface && text);
        if (!background || !surface || !text) {
            continue;
        }
        expect(name + ": text on the background is readable", tutorial::contrast(*text, *background) >= 4.5);
        expect(name + ": text on cards is readable", tutorial::contrast(*text, *surface) >= 4.5);
        expect(name + ": the accent colour is visible on the background",
               tutorial::contrast(*accent, *background) >= 3.0);
        // A dark theme has a dark background, a light theme a light one.
        expect(name + ": dark flag matches the background",
               theme.dark == (tutorial::luminance(*background) < 0.5));
    }

    expect("there are 14 themes", tutorial::themes.size() == 14);
    expect("find by id", tutorial::find_theme("dracula") != nullptr);
    expect("unknown id gives no theme", tutorial::find_theme("nothing") == nullptr);
    expect("a bad colour is rejected", !tutorial::parse_hex("#12345").has_value() &&
                                           !tutorial::parse_hex("123456x").has_value());
    expect("colour round trip", tutorial::to_hex(*tutorial::parse_hex("#2563eb")) == "#2563eb");
    expect("black on white has the highest contrast",
           tutorial::contrast({0, 0, 0}, {255, 255, 255}) > 20.9);

    if (failures == 0) {
        std::println("All theme checks passed.");
    }
    return failures == 0 ? 0 : 1;
}
