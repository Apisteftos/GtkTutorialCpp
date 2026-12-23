# Changelog

All notable changes to this project are listed here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added
- Overview screenshots in the README (`docs/overview.png`, `docs/dark.png`).
- This changelog.

## [1.0.0] - 2026-12-23

### Added
- Eleven examples for GTK 4 with gtkmm 4 (4.10 or newer), C++23 and CMake:
  1. `01_first_window`: application, window, header bar.
  2. `02_buttons_and_signals`: click counter, signals with `sigc::mem_fun` and lambdas.
  3. `03_layouts`: calculator keypad with `Gtk::Box` and `Gtk::Grid`.
  4. `04_input_widgets`: registration form with validation.
  5. `05_lists_and_tables`: book list with `Gtk::ColumnView`, sorting and search.
  6. `06_menus_and_dialogs`: text viewer with actions, shortcuts, file, message and about dialogs.
  7. `07_css_and_themes`: widget gallery, light and dark mode switch, CSS changed at run time.
  8. `08_custom_drawing`: live line chart drawn with Cairo.
  9. `09_threads`: progress bar with `std::jthread`, `std::stop_token` and `Glib::Dispatcher`.
  10. `10_settings_and_packaging`: saved settings, SVG icon, `.desktop` file, `.deb` package with CPack.
  11. `11_notes_app`: final project that combines examples 01 to 10, with its own icon, desktop file and `.deb` package.
- Every folder has its own `CMakeLists.txt` (also builds on its own), a `<topic>_example.md`
  and a `screenshot.png`. Folders 07 and 11 also have a dark mode screenshot.
- A shared style sheet, `common/style.css`, compiled into every program. It works with
  GTK 4.14 and newer, has no CSS variables and no libadwaita, and supports light and dark mode.
- Unit tests with CTest for the calculator, form validation, text statistics, chart data,
  settings and the notes store.
- `scripts/test_all.sh`: clean build with warnings as errors, per folder builds, a 5 second run of
  every app under Xvfb, CTest, a check that the md files match the sources, inspection of the
  `.deb` files and a scan for personal data.
- `scripts/shot.sh` for screenshots with `xdotool`, and `scripts/check_md.py` for the md check.

### Fixed
- Numbers in saved files and in the calculator no longer depend on the language settings of the
  user (thousands separators and decimal commas broke saving and loading).
- The saved window size of example 10 no longer shrinks at every start.
