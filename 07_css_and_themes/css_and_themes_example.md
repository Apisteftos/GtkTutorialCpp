# 07 - CSS and themes

## Goal

Change the look of an application. A widget gallery shows how GTK uses CSS,
how to switch between light and dark mode with a switch in the header bar,
and how to replace a style rule while the program runs.

## Screenshot

Light mode:

![Light mode](screenshot.png)

Dark mode:

![Dark mode](screenshot_dark.png)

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
// widgets and three ways to change their look: the dark mode
// switch (common/theme_switch.hpp), CSS classes on widgets, and
// a CSS provider that is replaced while the program runs.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <string>

#include "style.hpp"
#include "theme_switch.hpp"

class ThemeWindow : public Gtk::ApplicationWindow {
public:
    ThemeWindow()
    {
        tutorial::load_style();

        set_title("CSS and Themes");
        set_default_size(480, 600);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Light and dark mode: one switch in the header bar.
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 2 ===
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

        // === EXAMPLE 3 ===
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

        m_hint.set_label("Try the moon switch in the header bar and the slider.");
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

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(css_and_themes LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(css_and_themes main.cpp)
```

The dark mode switch is a small class in the `common` folder. All examples from
here on put it in their header bar.

### `common/theme_switch.hpp`

```cpp
// A switch for the header bar that changes between light and dark mode.
// It is introduced in example 07 and reused by the later examples.
#pragma once

#include <gtkmm.h>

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
    }

    // Read or set the switch, for example to restore a saved choice.
    bool is_dark() const { return m_switch.get_active(); }
    void set_dark(bool dark) { m_switch.set_active(dark); }

private:
    Gtk::Image m_icon;
    Gtk::Switch m_switch;
};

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

**No CSS variables.** The style sheet works with GTK 4.14, which does not know
`var(--name)`. A colour that is used in several places is written out each time.

**Priorities.** A provider is added with a priority. The application style sheet
uses `GTK_STYLE_PROVIDER_PRIORITY_APPLICATION`. The provider for the text size
uses `GTK_STYLE_PROVIDER_PRIORITY_USER`, which wins over it.

**Changing CSS at run time.** `Gtk::CssProvider::load_from_data` replaces the whole
content of a provider. The slider builds one rule with `std::format`
(the braces are doubled in a format string), loads it, and the widgets with the
class `preview` change at once.

## Reference

- Headers: `<gtkmm.h>`, `<format>`, `<string>`
- C++ standard: C++23
- GTK classes: `Gtk::CssProvider`, `Gtk::StyleContext`, `Gtk::Settings`,
  `Gtk::Switch`, `Gtk::Scale`, `Gtk::ProgressBar`, `Gtk::CheckButton`,
  `Gtk::Entry`, `Gtk::Button`, `Gtk::Image`, `Gtk::HeaderBar`
- CSS: `.card`, `.tag`, `alpha()`, `currentColor`
