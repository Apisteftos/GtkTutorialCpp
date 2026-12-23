# GtkTutorialCpp
Tutorial for GTK with C++23

Small examples for GTK 4 desktop apps with gtkmm 4 (4.10 or newer), C++23 and CMake.
Each folder teaches one idea, has its own `CMakeLists.txt` and a `<topic>_example.md`
with the goal, screenshot, full code, explanation and reference.

![All examples](docs/overview.png)

Dark mode (examples 07 to 11 have a switch in the header bar):

![Dark mode](docs/dark.png)

14 colour themes (Blue, Violet, Green, Dracula, Nord, Tokyo Night, Catppuccin
Mocha and Latte, Gruvbox Dark, Solarized Light, One Dark, Rose Pine, GitHub Dark and
Everforest Dark), chosen from a list in the header bar of examples 07, 08 and 11:

![Colour themes](docs/themes.png)

| Folder | Topic |
| --- | --- |
| [01_first_window](01_first_window/first_window_example.md) | Application, window, header bar |
| [02_buttons_and_signals](02_buttons_and_signals/buttons_and_signals_example.md) | Click counter, signals |
| [03_layouts](03_layouts/layouts_example.md) | Calculator keypad with Box and Grid |
| [04_input_widgets](04_input_widgets/input_widgets_example.md) | Registration form and validation |
| [05_lists_and_tables](05_lists_and_tables/lists_and_tables_example.md) | Book list with ColumnView, sorting and search |
| [06_menus_and_dialogs](06_menus_and_dialogs/menus_and_dialogs_example.md) | Text viewer with actions, menus and dialogs |
| [07_css_and_themes](07_css_and_themes/css_and_themes_example.md) | Dark mode switch, 14 colour themes, CSS at run time |
| [08_custom_drawing](08_custom_drawing/custom_drawing_example.md) | Live line chart with Cairo |
| [09_threads](09_threads/threads_example.md) | Progress bar with `std::jthread` and `Glib::Dispatcher` |
| [10_settings_and_packaging](10_settings_and_packaging/settings_and_packaging_example.md) | Saved settings, icon, `.desktop` file, `.deb` with CPack |
| [11_notes_app](11_notes_app/notes_app_example.md) | Final project that combines 01 to 10 |

All examples share one look: `common/style.css` is compiled into every program, with light and dark mode.
Some folders have a small test (`ctest`) for logic that does not need a window.

## Build

You need GCC 15 or newer (for `<print>`), CMake, and gtkmm 4 development files.

```bash
cmake -S . -B build
cmake --build build
```

Every example folder also builds on its own, for example
`cmake -S 01_first_window -B build/01`.

## Tests

```bash
scripts/test_all.sh
```

The script builds everything with warnings as errors (all examples together and each folder on its
own), starts each app under Xvfb, runs the unit tests, checks that the code in the md files matches
the sources, builds the `.deb` of folder 10 and scans the files for personal data.
It needs `xvfb-run`, `python3`, `dpkg-deb`, `dpkg-shlibdeps` and `file`.

`scripts/shot.sh` starts an example under Xvfb, replays `xdotool` actions and saves a screenshot.

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## License

MIT, see [LICENSE](LICENSE).
