# 01 - First window

## Goal

Open a window with gtkmm 4. You learn the three parts every GTK program has:
an application object, a window class and a main loop. The window gets a
header bar and a card with two labels, and it keeps looking right when you
resize it.

## Screenshot

![First window](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 01_first_window -B build/01_first_window
cmake --build build/01_first_window
./build/01_first_window/first_window
```

The folder builds on its own. To build all examples at once, run
`cmake -S . -B build && cmake --build build`.

## Code

### `main.cpp`

```cpp
// ============================================================
// 01 - First window
//
// The smallest useful gtkmm application: one application object,
// one window, a header bar and a card with two labels.
// ============================================================

#include <gtkmm.h>

#include "style.hpp"

// === EXAMPLE 1 ===
// A window is a class that derives from Gtk::ApplicationWindow.
// Widgets are members, so they live as long as the window.
class FirstWindow : public Gtk::ApplicationWindow {
public:
    FirstWindow()
    {
        tutorial::load_style();

        set_title("First Window");
        set_default_size(480, 320);

        // === EXAMPLE 2 ===
        // The header bar replaces the classic title bar.
        // It shows the window title automatically.
        set_titlebar(m_header);

        // === EXAMPLE 3 ===
        // Widgets are put together like boxes in boxes.
        // A Gtk::Box stacks its children and "append" adds one.
        m_title.set_label("Hello, GTK 4");
        m_title.add_css_class("title-1");

        m_text.set_label("Built with C++23 and gtkmm 4.");
        m_text.set_wrap(true);
        m_text.set_max_width_chars(36);
        m_text.add_css_class("dim");

        m_card.add_css_class("card");
        m_card.append(m_title);
        m_card.append(m_text);

        // The card keeps its natural size and stays in the middle
        // when the window is resized.
        m_card.set_halign(Gtk::Align::CENTER);
        m_card.set_valign(Gtk::Align::CENTER);
        m_card.set_margin(18);
        set_child(m_card);
    }

private:
    Gtk::HeaderBar m_header;
    Gtk::Box m_card{Gtk::Orientation::VERTICAL, 6};
    Gtk::Label m_title;
    Gtk::Label m_text;
};

// === EXAMPLE 4 ===
// The application object starts GTK, creates the window and
// runs the main loop until the window is closed.
int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.firstwindow");
    return app->make_window_and_run<FirstWindow>(argc, argv);
}
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(first_window LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(first_window main.cpp)
```

The two shared files below are used by every example. They keep the CMake
settings and the styling out of the lesson code. The look itself is in
[common/style.css](../common/style.css).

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

### `common/GtkTutorial.cmake`

```cmake
# Shared CMake helper for all examples.
# Every example folder includes this file, so each folder also builds on its own.

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0>=4.10)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TUTORIAL_WERROR "Treat compiler warnings as errors" OFF)

set(TUTORIAL_COMMON_DIR "${CMAKE_CURRENT_LIST_DIR}")

# The style sheet is read here and compiled into the program as a string,
# so the program does not need to find style.css at run time.
file(READ "${TUTORIAL_COMMON_DIR}/style.css" TUTORIAL_STYLE_CSS)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${TUTORIAL_COMMON_DIR}/style.css")

# add_tutorial_example(<target> <sources...>)
function(add_tutorial_example target)
    configure_file("${TUTORIAL_COMMON_DIR}/style_css.hpp.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/generated/style_css.hpp" @ONLY)

    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE PkgConfig::GTKMM)
    target_include_directories(${target} PRIVATE
        "${TUTORIAL_COMMON_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(TUTORIAL_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
endfunction()

# add_tutorial_test(<target> <sources...>)
# A small test program without GTK. It is run by CTest.
function(add_tutorial_test target)
    add_executable(${target} ${ARGN})
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(TUTORIAL_WERROR)
        target_compile_options(${target} PRIVATE -Werror)
    endif()
    add_test(NAME ${target} COMMAND ${target})
endfunction()
```

## Explanation

**The application.** `Gtk::Application::create` makes the application object
with a unique id. `make_window_and_run<FirstWindow>` starts GTK, creates one
`FirstWindow` and runs the main loop. The loop waits for events (clicks, key
presses, redraws) and returns when the last window is closed.

**The window class.** A window derives from `Gtk::ApplicationWindow`. The
child widgets are members of the class. Because members are created before the
constructor body runs and destroyed after the window, there is no need for
`new` or `delete`.

**The header bar.** `set_titlebar` puts a `Gtk::HeaderBar` in place of the
normal title bar. When it has no title widget of its own, it shows the window
title. Later examples add buttons with `pack_start` and `pack_end`.

**Containers.** GTK 4 windows hold one child. To show more, use a container
such as `Gtk::Box`, which stacks children in one direction. `append` adds a
child at the end. The number in `Gtk::Box{VERTICAL, 6}` is the space between
children in pixels. All examples use 6, 12 or 18 pixels.

**Resizing.** The card has `halign` and `valign` set to `CENTER`, so it keeps
its natural size and stays in the middle. The text label wraps and has a
maximum width, so a narrow window never cuts it off.

**Styling.** `tutorial::load_style()` loads the shared style sheet once. The
CSS text is compiled into the program by CMake, so the program does not need
to find a file at run time. Widgets pick up rules through CSS classes:
`add_css_class("card")` gives the box the rounded card look, and `title-1` is
a class that GTK itself provides.

## Reference

- Headers: `<gtkmm.h>`
- C++ standard: C++23 (`<print>` and `<format>` are used from example 02 on)
- gtkmm: 4.10 or newer
- GTK classes: `Gtk::Application`, `Gtk::ApplicationWindow`, `Gtk::HeaderBar`,
  `Gtk::Box`, `Gtk::Label`, `Gtk::CssProvider`
