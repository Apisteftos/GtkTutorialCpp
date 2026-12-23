# GtkTutorialCpp
Tutorial for GTK with C++23

Small examples for GTK 4 desktop apps with gtkmm 4 (4.10 or newer), C++23 and CMake.
Each folder teaches one idea, has its own `CMakeLists.txt` and a `<topic>_example.md`
with the goal, screenshot, full code, explanation and reference.

| Folder | Topic |
| --- | --- |
| [01_first_window](01_first_window/first_window_example.md) | Application, window, header bar |
| [02_buttons_and_signals](02_buttons_and_signals/buttons_and_signals_example.md) | Click counter, signals |

More folders follow: layouts, input widgets, lists, menus and dialogs, CSS and themes,
custom drawing, threads, settings and packaging, and a final notes app.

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

The script builds everything with warnings as errors, starts each app under Xvfb,
runs the unit tests and checks that the code in the md files matches the sources.
It needs `xvfb-run`, `python3` and `dpkg-deb`.

## License

MIT, see [LICENSE](LICENSE).
