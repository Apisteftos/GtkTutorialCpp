# 10 - Settings and packaging

## Goal

Make a program that remembers its settings and can be installed. The greeter
saves dark mode, greeting, text size and window size when it closes and restores
them at the next start. CMake installs the program with an icon and a desktop
file, and CPack builds a `.deb` package from it.

## Screenshot

![Greeter](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 10_settings_and_packaging -B build/10_settings_and_packaging
cmake --build build/10_settings_and_packaging
./build/10_settings_and_packaging/greeter
ctest --test-dir build/10_settings_and_packaging
```

Build the package (it is only inspected, not installed):

```bash
cd build/10_settings_and_packaging
cpack -G DEB
dpkg-deb -I gtktutorial-greeter_1.0.0_amd64.deb
dpkg-deb -c gtktutorial-greeter_1.0.0_amd64.deb
```

## Code

### `main.cpp`

```cpp
// ============================================================
// 10 - Settings and packaging
//
// A small greeter that remembers its settings: dark mode, greeting,
// text size and window size. They are saved to a file when the window
// closes and loaded at the next start. The CMake file also installs
// the program, its icon and its desktop file, and builds a .deb package.
// The file format is in settings.hpp.
// ============================================================

#include <gtkmm.h>

#include <filesystem>
#include <format>
#include <print>
#include <string>

#include "settings.hpp"
#include "style.hpp"
#include "theme_switch.hpp"

class GreeterWindow : public Gtk::ApplicationWindow {
public:
    GreeterWindow()
    {
        tutorial::load_style();

        // === EXAMPLE 1 ===
        // Where to save: the user's config folder, in a folder of this program.
        // On Linux this is ~/.config unless XDG_CONFIG_HOME says otherwise.
        m_path = std::filesystem::path(Glib::get_user_config_dir()) / "gtktutorial-greeter" / "settings.conf";
        const app::Settings settings = app::load(m_path);

        set_title("Greeter");
        set_default_size(settings.width, settings.height);
        set_titlebar(m_header);
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 2 ===
        // Apply the loaded values to the widgets.
        m_theme_switch.set_dark(settings.dark);

        m_greeting_entry.set_text(settings.greeting);
        m_greeting_entry.signal_changed().connect([this] { update_preview(); });

        m_size.set_adjustment(Gtk::Adjustment::create(settings.text_size, app::min_text_size,
                                                      app::max_text_size, 1, 4));
        m_size.signal_value_changed().connect([this] { update_preview(); });

        m_preview.add_css_class("preview");
        m_preview.set_wrap(true);
        m_preview.set_vexpand(true);

        m_provider = Gtk::CssProvider::create();
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(), m_provider, GTK_STYLE_PROVIDER_PRIORITY_USER);

        // === EXAMPLE 3 ===
        // Save when the window is about to close. "false" at the end of
        // the handler lets GTK close the window as usual.
        signal_close_request().connect(
            [this] {
                save_settings();
                return false;
            },
            false);

        add_row("Greeting", m_greeting_entry);
        add_row("Text size", m_size);

        m_preview_card.add_css_class("card");
        m_preview_card.append(m_preview);

        m_note.set_label("Settings are saved when you close the window.");
        m_note.add_css_class("dim");
        m_note.set_halign(Gtk::Align::START);

        m_root.set_margin(18);
        m_root.append(m_form);
        m_root.append(m_preview_card);
        m_root.append(m_note);
        set_child(m_root);

        update_preview();
    }

private:
    void add_row(const std::string& title, Gtk::Widget& widget)
    {
        auto* label = Gtk::make_managed<Gtk::Label>(title);
        label->set_halign(Gtk::Align::START);
        label->add_css_class("card-title");
        m_form.append(*label);
        m_form.append(widget);
    }

    void update_preview()
    {
        m_preview.set_label(m_greeting_entry.get_text());
        m_provider->load_from_data(std::format(".preview {{ font-size: {}px; }}", m_size.get_value_as_int()));
    }

    void save_settings()
    {
        app::Settings settings;
        settings.dark = m_theme_switch.is_dark();
        settings.text_size = m_size.get_value_as_int();
        settings.greeting = m_greeting_entry.get_text();
        // The default size follows the size the user has given the window.
        get_default_size(settings.width, settings.height);
        if (!app::save(settings, m_path)) {
            std::println(stderr, "The settings could not be saved.");
        }
    }

    std::filesystem::path m_path;

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    Gtk::Box m_root{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_form{Gtk::Orientation::VERTICAL, 6};
    Gtk::Entry m_greeting_entry;
    Gtk::SpinButton m_size;
    Gtk::Box m_preview_card{Gtk::Orientation::VERTICAL};
    Gtk::Label m_preview;
    Gtk::Label m_note;
    Glib::RefPtr<Gtk::CssProvider> m_provider;
};

int main(int argc, char* argv[])
{
    // The application id is also the name of the icon and of the .desktop file.
    auto app = Gtk::Application::create("org.example.gtktutorial.greeter");
    return app->make_window_and_run<GreeterWindow>(argc, argv);
}
```

### `settings_test.cpp`

```cpp
// Tests for settings.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <filesystem>
#include <locale>
#include <fstream>
#include <print>
#include <string>

#include "settings.hpp"

static int failures = 0;

// glibmm sets the C++ locale of a GTK program to the locale of the user.
// In some languages numbers then get a thousands separator (1.000 or 1 000).
// This facet does the same, so the tests find code that depends on the locale.
struct GroupedNumbers : std::numpunct<char> {
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
};

static void expect(const std::string& what, bool ok)
{
    if (!ok) {
        std::println("FAIL {}", what);
        ++failures;
    }
}

int main()
{
    std::locale::global(std::locale(std::locale::classic(), new GroupedNumbers));

    // Round trip: what is saved can be loaded again.
    const auto folder = std::filesystem::temp_directory_path() / "gtktutorial_settings_test";
    std::filesystem::remove_all(folder);
    const auto file = folder / "sub" / "settings.conf";

    app::Settings original;
    original.dark = true;
    original.text_size = 31;
    original.greeting = "Good morning = welcome";
    original.width = 1700;
    original.height = 500;

    expect("save creates the folder and file", app::save(original, file));
    const app::Settings loaded = app::load(file);
    expect("dark survives", loaded.dark);
    expect("text size survives", loaded.text_size == 31);
    expect("greeting with '=' survives", loaded.greeting == "Good morning = welcome");
    expect("size survives", loaded.width == 1700 && loaded.height == 500);
    std::filesystem::remove_all(folder);

    // A missing file gives the defaults.
    const app::Settings missing = app::load(folder / "none.conf");
    expect("missing file gives defaults", missing.text_size == app::Settings{}.text_size && !missing.dark);

    // Broken input does no harm.
    const app::Settings broken = app::from_text("nonsense\nunknown=5\ntext_size=abc\ndark=1\n");
    expect("broken lines are ignored", broken.dark);
    expect("invalid number keeps the default", broken.text_size == app::Settings{}.text_size);

    // Values are kept in range.
    expect("text size too small", app::from_text("text_size=2\n").text_size == app::min_text_size);
    expect("text size too large", app::from_text("text_size=999\n").text_size == app::max_text_size);
    expect("window size too small", app::from_text("width=1\n").width == 200);

    // Line breaks cannot break the file.
    app::Settings multiline;
    multiline.greeting = "one\ntwo";
    expect("line break becomes a space", app::from_text(app::to_text(multiline)).greeting == "one two");

    // Windows line endings are accepted.
    expect("CRLF line endings", app::from_text("greeting=Hi\r\ntext_size=12\r\n").greeting == "Hi");

    if (failures == 0) {
        std::println("settings_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
```

### `settings.hpp`

```cpp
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
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(settings_and_packaging VERSION 1.0.0 LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)
include(GNUInstallDirs)

enable_testing()

add_tutorial_example(settings_and_packaging main.cpp settings.hpp)
set_target_properties(settings_and_packaging PROPERTIES OUTPUT_NAME greeter)

# Saving and loading do not need a window, so they have their own test.
add_tutorial_test(settings_test settings_test.cpp)

# === Installing ===
# The program, the desktop file and the icon go to the usual places.
set(app_id org.example.gtktutorial.greeter)
install(TARGETS settings_and_packaging RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${app_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${app_id}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# === Packaging ===
# "cpack -G DEB" in the build folder makes the .deb file. This is only set up
# when the folder is built on its own, because a package describes one program.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME gtktutorial-greeter)
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Small GTK 4 example that saves its settings")
    set(CPACK_PACKAGE_CONTACT "GtkTutorialCpp contributors <noreply@example.org>")
    set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
    set(CPACK_DEBIAN_PACKAGE_SECTION utils)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON) # finds the needed libraries automatically
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    include(CPack)
endif()
```

The application files that CMake installs:

### `org.example.gtktutorial.greeter.desktop`

```ini
[Desktop Entry]
Type=Application
Name=Greeter
Comment=Small example for saved settings and packaging
Exec=greeter
Icon=org.example.gtktutorial.greeter
Terminal=false
Categories=Utility;GTK;
StartupNotify=true
```

### `org.example.gtktutorial.greeter.svg`

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
  <defs>
    <linearGradient id="background" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#3b82f6"/>
      <stop offset="1" stop-color="#1d4ed8"/>
    </linearGradient>
  </defs>
  <rect x="8" y="8" width="112" height="112" rx="26" fill="url(#background)"/>
  <path d="M34 40h60a10 10 0 0 1 10 10v28a10 10 0 0 1-10 10H60l-18 16V88h-8a10 10 0 0 1-10-10V50a10 10 0 0 1 10-10z" fill="#ffffff"/>
  <circle cx="44" cy="64" r="6" fill="#2563eb"/>
  <circle cx="64" cy="64" r="6" fill="#2563eb"/>
  <circle cx="84" cy="64" r="6" fill="#2563eb"/>
</svg>
```

## Explanation

**Where to save.** Settings belong in the user's config folder. `Glib::get_user_config_dir()`
returns it (`~/.config` on most systems, or the value of `XDG_CONFIG_HOME`). The program
uses its own sub folder, so it never overwrites the files of another program.

**File format.** The format is one `key=value` per line. It is simple to read and to
write by hand. `settings.hpp` has no GTK code: `to_text` and `from_text` turn the
settings into text and back, `save` and `load` handle the file. Loading is forgiving.
A missing file, unknown keys, broken lines and numbers that are not numbers all give
default values, and the text size is kept in its range. A program must never refuse
to start because of an old or damaged settings file. `settings_test.cpp` checks these
cases with CTest, including a full save and load round trip in a temporary folder.

**When to save.** `signal_close_request` fires when the user closes the window. The
handler saves and returns `false`, which lets GTK continue closing. The second
argument `false` of `connect` makes the handler run before the default one. The window
size comes from `get_default_size`, which GTK keeps up to date when the user resizes.

**Installing.** `install(TARGETS ...)` and `install(FILES ...)` say where files go.
`GNUInstallDirs` gives the usual names: `bin` for programs, `share/applications`
for the desktop file and `share/icons/hicolor/scalable/apps` for a scalable icon. The
application id `org.example.gtktutorial.greeter` is the name of the desktop file and
of the icon, so desktops find them together. `OUTPUT_NAME greeter` makes the program
file short while the CMake target keeps the longer name.

**Desktop file and icon.** The `.desktop` file tells the desktop the name, the command
(`Exec`), the icon and the menu category. The icon is a hand written SVG. SVG scales to
every size, so one file is enough.

**Package.** `include(CPack)` creates the `package` machinery from the `CPACK_*`
variables. `CPACK_DEBIAN_PACKAGE_SHLIBDEPS` lets CPack find the libraries the program
needs (the `Depends` line). `CPACK_PACKAGING_INSTALL_PREFIX` makes the files go to
`/usr`. The package is only set up when this folder is built on its own, because one
package describes one program, and the top level project builds many.

**Numbers and the locale.** glibmm sets the C++ locale of a GTK program to the locale of the
user. In some languages `std::ostringstream` then writes `1000` as `1.000`, and reading
the file back fails. That is why `to_text` uses `std::format`, which does not use the
locale, and why `settings_test.cpp` installs a locale with a thousands separator
before it runs.

## Reference

- Headers: `<gtkmm.h>`, `<algorithm>`, `<charconv>`, `<filesystem>`, `<format>`,
  `<fstream>`, `<print>`, `<sstream>`, `<string>`, `<string_view>`
- C++ standard: C++23 (`std::filesystem`, `std::from_chars`, `std::ranges::replace`)
- GTK and GLib: `Gtk::ApplicationWindow::signal_close_request`, `Glib::get_user_config_dir`,
  `Gtk::SpinButton`, `Gtk::Entry`, `Gtk::CssProvider`
- CMake: `install`, `GNUInstallDirs`, `CPack` (DEB generator)
- Testing: CTest
