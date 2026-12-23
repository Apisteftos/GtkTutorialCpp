# 07 - CSS and themes

## Goal

Change the look of an application. A widget gallery shows how GTK uses CSS,
how to switch between light and dark mode with a switch in the header bar,
how to choose one of 14 colour themes from a drop-down list, and how to
replace a style rule while the program runs.

## Screenshot

Light mode:

![Light mode](screenshot.png)

Dark mode:

![Dark mode](screenshot_dark.png)

All 14 themes, from the drop-down list in the header bar:

![All themes](../docs/themes.png)

## Build and run

From the repository root:

```bash
cmake -S 07_css_and_themes -B build/07_css_and_themes
cmake --build build/07_css_and_themes
./build/07_css_and_themes/css_and_themes
```

## Code

### `main.cpp`

```cpp
// ============================================================
// 07 - CSS and themes
//
// GTK draws widgets with CSS. This example shows a gallery of
// widgets and four ways to change their look: the dark mode
// switch (common/theme_switch.hpp), a list of colour themes
// (common/theme_picker.hpp), CSS classes on widgets, and a CSS
// provider that is replaced while the program runs.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <string>

#include "style.hpp"
#include "theme_picker.hpp"
#include "theme_switch.hpp"

class ThemeWindow : public Gtk::ApplicationWindow {
public:
    ThemeWindow()
    {
        tutorial::load_style();

        set_title("CSS and Themes");
        set_default_size(560, 600);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Light and dark mode: one switch in the header bar.
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 2 ===
        // Colour themes: a drop-down list with 14 themes. Choosing one calls
        // tutorial::set_theme(), which builds the CSS for that theme from the
        // template in common/style.css and loads it. All windows change at
        // once. This window has no code for colours at all.
        m_header.pack_end(m_theme_picker);

        // === EXAMPLE 3 ===
        // CSS classes. A class is just a name on a widget. The style sheet
        // decides what the name looks like, so the code stays free of colours.
        // "card", "dim" and "tag" are defined in common/style.css;
        // "suggested-action" and "destructive-action" come from GTK itself.
        m_title.set_label("Widget gallery");
        m_title.add_css_class("title-2");
        m_title.set_halign(Gtk::Align::START);

        m_normal.set_label("Normal");
        m_primary.set_label("Suggested");
        m_primary.add_css_class("suggested-action");
        m_danger.set_label("Destructive");
        m_danger.add_css_class("destructive-action");
        m_buttons.append(m_normal);
        m_buttons.append(m_primary);
        m_buttons.append(m_danger);

        m_entry.set_text("A text entry");
        m_check.set_label("A check button");
        m_check.set_active(true);
        m_progress.set_fraction(0.6);

        for (const char* name : {"gtk", "cpp", "css"}) {
            auto* tag = Gtk::make_managed<Gtk::Label>(name);
            tag->add_css_class("tag");
            m_tags.append(*tag);
        }

        m_gallery.add_css_class("card");
        m_gallery.add_css_class("preview");
        m_gallery.append(m_buttons);
        m_gallery.append(m_entry);
        m_gallery.append(m_check);
        m_gallery.append(m_progress);
        m_gallery.append(m_tags);

        // === EXAMPLE 4 ===
        // A CSS provider can be replaced at run time. Every change of the
        // slider writes a new rule and loads it. Only the widgets with
        // the class "preview" are affected.
        m_size_label.set_label("Text size");
        m_size_label.set_halign(Gtk::Align::START);
        m_size.set_range(10, 22);
        m_size.set_increments(1, 2);
        m_size.set_value(14);
        m_size.set_hexpand(true);
        m_size.signal_value_changed().connect([this] { apply_text_size(); });

        m_size_row.append(m_size_label);
        m_size_row.append(m_size);

        m_provider = Gtk::CssProvider::create();
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(), m_provider, GTK_STYLE_PROVIDER_PRIORITY_USER);
        apply_text_size();

        m_hint.set_label("Try the themes, the moon switch and the slider in the header bar.");
        m_hint.set_wrap(true);
        m_hint.set_halign(Gtk::Align::START);
        m_hint.add_css_class("dim");

        m_content.set_margin(18);
        m_content.append(m_title);
        m_content.append(m_gallery);
        m_content.append(m_size_row);
        m_content.append(m_hint);

        m_scroll.set_child(m_content);
        m_scroll.set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
        set_child(m_scroll);
    }

private:
    void apply_text_size()
    {
        const auto css = std::format(".preview {{ font-size: {}px; }}", static_cast<int>(m_size.get_value()));
        m_provider->load_from_data(css);
    }

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    tutorial::ThemePicker m_theme_picker;

    Gtk::ScrolledWindow m_scroll;
    Gtk::Box m_content{Gtk::Orientation::VERTICAL, 12};
    Gtk::Label m_title;
    Gtk::Box m_gallery{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_buttons{Gtk::Orientation::HORIZONTAL, 6};
    Gtk::Button m_normal;
    Gtk::Button m_primary;
    Gtk::Button m_danger;
    Gtk::Entry m_entry;
    Gtk::CheckButton m_check;
    Gtk::ProgressBar m_progress;
    Gtk::Box m_tags{Gtk::Orientation::HORIZONTAL, 6};

    Gtk::Box m_size_row{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Label m_size_label;
    Gtk::Scale m_size;
    Gtk::Label m_hint;
    Glib::RefPtr<Gtk::CssProvider> m_provider;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.themes");
    return app->make_window_and_run<ThemeWindow>(argc, argv);
}
```

### `themes_test.cpp`

```cpp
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
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(css_and_themes LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(css_and_themes main.cpp)

# The colours of all themes are checked without a window.
# The test reads the same generated style sheet as the program.
add_tutorial_test(themes_test themes_test.cpp)
target_include_directories(themes_test PRIVATE
    "${TUTORIAL_COMMON_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/generated")
```

The dark mode switch, the theme list and the style loader are small files in the
`common` folder. The style sheet itself is [common/style.css](../common/style.css).
Examples 08 to 11 put the switch in their header bar, and example 11 also has the
theme list.

### `common/theme_switch.hpp`

```cpp
// A switch for the header bar that changes between light and dark mode.
// It is introduced in example 07 and reused by the later examples.
// A theme with its own palette is either light or dark, so the switch
// follows that theme and is disabled while it is active.
#pragma once

#include <gtkmm.h>

#include "style.hpp"

namespace tutorial {

class ThemeSwitch : public Gtk::Box {
public:
    ThemeSwitch() : Gtk::Box(Gtk::Orientation::HORIZONTAL, 6)
    {
        m_icon.set_from_icon_name("weather-clear-night-symbolic");
        m_switch.set_valign(Gtk::Align::CENTER);
        set_tooltip_text("Dark mode");
        append(m_icon);
        append(m_switch);

        // GTK reads the dark preference from its global settings object.
        // Changing the property redraws every window at once.
        auto settings = Gtk::Settings::get_default();
        m_switch.set_active(settings->property_gtk_application_prefer_dark_theme().get_value());
        m_switch.property_active().signal_changed().connect([this] {
            Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(
                m_switch.get_active());
        });

        signal_theme_changed().connect(sigc::mem_fun(*this, &ThemeSwitch::on_theme_changed));
        on_theme_changed();
    }

    // Read or set the switch, for example to restore a saved choice.
    bool is_dark() const { return m_switch.get_active(); }
    void set_dark(bool dark) { m_switch.set_active(dark); }

private:
    void on_theme_changed()
    {
        const Theme& theme = current_theme();
        if (theme.has_palette) {
            m_switch.set_active(theme.dark);
        }
        set_sensitive(!theme.has_palette);
        set_tooltip_text(theme.has_palette ? "This theme is always light or dark" : "Dark mode");
    }

    Gtk::Image m_icon;
    Gtk::Switch m_switch;
};

} // namespace tutorial
```

### `common/theme_picker.hpp`

```cpp
// A drop-down list with all colour themes for the header bar.
// Choosing an entry calls tutorial::set_theme(), which changes every window.
#pragma once

#include <gtkmm.h>

#include <string>
#include <string_view>
#include <vector>

#include "style.hpp"

namespace tutorial {

class ThemePicker : public Gtk::DropDown {
public:
    ThemePicker()
    {
        std::vector<Glib::ustring> names;
        for (const Theme& theme : themes) {
            names.emplace_back(std::string(theme.name));
        }
        set_model(Gtk::StringList::create(names));
        set_valign(Gtk::Align::CENTER);
        set_tooltip_text("Colour theme");

        show_current();
        signal_theme_changed().connect(sigc::mem_fun(*this, &ThemePicker::show_current));
        property_selected().signal_changed().connect([this] {
            const auto index = get_selected();
            if (index < themes.size()) {
                set_theme(themes[index].id);
            }
        });
    }

    // The id of the chosen theme, for example to save it.
    std::string theme_id() const { return std::string(current_theme().id); }

    // Chooses a theme by id, for example to restore a saved choice.
    void select_theme(std::string_view id) { set_theme(id); show_current(); }

private:
    void show_current()
    {
        for (std::size_t i = 0; i < themes.size(); ++i) {
            if (&themes[i] == &current_theme()) {
                set_selected(static_cast<guint>(i));
            }
        }
    }
};

} // namespace tutorial
```

### `common/style.hpp`

```cpp
// Loads the shared style sheet (common/style.css) for the whole application
// and keeps track of the active colour theme (see themes.hpp).
// Every example calls tutorial::load_style() once, so the lesson code
// does not need any styling code of its own.
#pragma once

#include <gtkmm.h>

#include <cstdlib>
#include <string>
#include <string_view>

#include "style_css.hpp"
#include "themes.hpp"

namespace tutorial {

namespace detail {

struct StyleState {
    Glib::RefPtr<Gtk::CssProvider> provider;
    const Theme* theme = &default_theme();
    sigc::signal<void()> changed;
};

inline StyleState& style_state()
{
    static StyleState state;
    return state;
}

} // namespace detail

// The theme that is active now.
inline const Theme& current_theme()
{
    return *detail::style_state().theme;
}

// Emitted after every theme change. Widgets that draw with Cairo connect
// to it and redraw, because CSS cannot change what they draw.
inline sigc::signal<void()>& signal_theme_changed()
{
    return detail::style_state().changed;
}

// The accent colour of the active theme, for drawing code.
inline Gdk::RGBA accent_color()
{
    return Gdk::RGBA(std::string(current_theme().accent));
}

// Loads the style sheet once. The environment variable GTKTUTORIAL_THEME
// can name a theme id for a run, for example "dracula" (used for screenshots).
inline void load_style()
{
    auto& state = detail::style_state();
    if (state.provider) {
        return;
    }

    bool from_environment = false;
    if (const char* wanted = std::getenv("GTKTUTORIAL_THEME")) {
        if (const Theme* theme = find_theme(wanted)) {
            state.theme = theme;
            from_environment = true;
        }
    }

    state.provider = Gtk::CssProvider::create();
    state.provider->load_from_data(make_css(*state.theme, style_css));
    Gtk::StyleContext::add_provider_for_display(
        Gdk::Display::get_default(), state.provider,
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    if (state.theme->has_palette) {
        Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(state.theme->dark);
    }
    if (from_environment) {
        // Widgets that were created before this call show the old theme.
        state.changed.emit();
    }
}

// Switches to another theme by id. Returns false for an unknown id.
// All windows of the program change at once, because the provider
// is registered for the whole display.
inline bool set_theme(std::string_view id)
{
    const Theme* theme = find_theme(id);
    if (!theme) {
        return false;
    }
    load_style();

    auto& state = detail::style_state();
    state.theme = theme;
    state.provider->load_from_data(make_css(*theme, style_css));
    if (theme->has_palette) {
        // A palette is either light or dark. GTK needs to know which one,
        // so that widgets without a rule of their own match.
        Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(theme->dark);
    }
    state.changed.emit();
    return true;
}

} // namespace tutorial
```

### `common/themes.hpp`

```cpp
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
```

## Explanation

**CSS in GTK.** Every widget has a CSS node (`button`, `entry`, `progressbar`)
and can have style classes. A rule such as `.card { border-radius: 12px; }`
applies to every widget with the class `card`. GTK's CSS is close to web CSS but
has its own properties. For example, there is no `overflow` property: use
`set_overflow` on the widget.

**Classes in code.** `add_css_class("suggested-action")` is all the code needs.
The colours live in [common/style.css](../common/style.css). To change the look of
the whole application, edit that file and no C++.

**Light and dark mode.** GTK keeps global settings in `Gtk::Settings`. The property
`gtk-application-prefer-dark-theme` switches all windows at once. The theme
colours (window background, text colour) change by themselves. The style sheet
therefore avoids fixed grey colours. Cards, tags and borders use the *current
text colour with some transparency*, for example `alpha(currentColor, 0.06)`, which
is a light tint on a dark background and a dark tint on a light one. The accent
colour has enough contrast with white text in both modes.

**Colour themes.** A theme is one line in the list in
[common/themes.hpp](../common/themes.hpp): an id, a name and an accent colour.
The first three (Blue, Violet, Green) only change the accent colour and follow the
light and dark switch. The other eleven (Dracula, Nord, Tokyo Night, Catppuccin
Mocha and Latte, Gruvbox Dark, Solarized Light, One Dark, Rose Pine, GitHub Dark,
Everforest Dark) bring their own background, surface and text colour. Such a
theme is either light or dark, so the switch follows it and is disabled.

**One style sheet, many themes.** The style sheet has no CSS variables, because
GTK 4.14 does not know `var(--name)`. Instead, `style.css` is a template: the
colours of the theme are placeholders between two at-signs. `tutorial::make_css()`
fills them in with `std::string` operations and the result goes to the provider
with `load_from_data`. Choosing another theme builds the text again and loads it
again. The hover and pressed colours are mixed from the accent colour, and the
text on an accent button is white or near black, whichever has more contrast.
The block between `palette:begin` and `palette:end` holds the rules that only
themes with a palette need. It is cut out for the others.

**Drawing code.** CSS cannot change what Cairo draws. The chart in example 08 and
the note bars in example 11 take the accent colour from `tutorial::accent_color()`
and redraw when `tutorial::signal_theme_changed()` fires.

**Testing the colours.** `themes.hpp` has no GTK code, so `themes_test.cpp`
checks all themes without a window. Every colour must be valid, text must have a
contrast ratio of at least 4.5 to 1 on the background, on cards and on the accent
colour (the WCAG rule for normal text), no placeholder may be left in the CSS,
and the dark flag must match the background. A new theme with unreadable colours
fails the test. The environment variable `GTKTUTORIAL_THEME` (for example
`GTKTUTORIAL_THEME=dracula ./css_and_themes`) starts any example with a theme,
which is also how the test script and the screenshots work.

**Add your own theme.** Add one line to the list in `themes.hpp` and change the
number in the array type and in the test. Run the test to see whether the text is
readable.

**Priorities.** A provider is added with a priority. The application style sheet
uses `GTK_STYLE_PROVIDER_PRIORITY_APPLICATION`. The provider for the text size
uses `GTK_STYLE_PROVIDER_PRIORITY_USER`, which wins over it.

**Changing CSS at run time.** `Gtk::CssProvider::load_from_data` replaces the whole
content of a provider. The slider builds one rule with `std::format`
(the braces are doubled in a format string), loads it, and the widgets with the
class `preview` change at once.

## Reference

- Headers: `<gtkmm.h>`, `<format>`, `<string>`, `<string_view>`, `<array>`,
  `<charconv>`, `<cmath>`, `<optional>`, `<algorithm>`
- C++ standard: C++23
- GTK classes: `Gtk::CssProvider`, `Gtk::StyleContext`, `Gtk::Settings`,
  `Gtk::Switch`, `Gtk::Scale`, `Gtk::ProgressBar`, `Gtk::CheckButton`,
  `Gtk::Entry`, `Gtk::Button`, `Gtk::Image`, `Gtk::HeaderBar`, `Gtk::DropDown`,
  `Gtk::StringList`
- CSS: `.card`, `.tag`, `alpha()`, `currentColor`, `:not()`
