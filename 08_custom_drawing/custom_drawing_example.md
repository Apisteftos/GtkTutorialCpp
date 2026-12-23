# 08 - Custom drawing

## Goal

Draw your own widget content. A live line chart uses `Gtk::DrawingArea` and
Cairo. A timer adds a new value every 250 ms and the chart scrolls to the left.
The chart adapts to the window size and works in light and dark mode.

## Screenshot

![Live chart](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 08_custom_drawing -B build/08_custom_drawing
cmake --build build/08_custom_drawing
./build/08_custom_drawing/custom_drawing
ctest --test-dir build/08_custom_drawing
```

## Code

### `main.cpp`

```cpp
// ============================================================
// 08 - Custom drawing
//
// A live line chart drawn with Cairo. Gtk::DrawingArea gives an empty
// surface and calls our draw function whenever it needs to be painted.
// A timer adds a new value every 250 ms. The data is in chart_data.hpp.
// ============================================================

#include <gtkmm.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <random>

#include "chart_data.hpp"
#include "style.hpp"
#include "theme_picker.hpp"
#include "theme_switch.hpp"

class ChartWindow : public Gtk::ApplicationWindow {
public:
    ChartWindow()
    {
        tutorial::load_style();
        // Cairo drawing is not touched by CSS. When the theme changes, the
        // chart has to be drawn again to get the new accent colour.
        tutorial::signal_theme_changed().connect(sigc::mem_fun(m_area, &Gtk::DrawingArea::queue_draw));

        set_title("Live Chart");
        set_default_size(640, 420);
        set_titlebar(m_header);

        m_header.pack_end(m_theme_switch);
        m_header.pack_end(m_theme_picker);

        m_pause.set_icon_name("media-playback-pause-symbolic");
        m_pause.set_tooltip_text("Pause or continue");
        m_pause.signal_clicked().connect(sigc::mem_fun(*this, &ChartWindow::toggle_running));
        m_header.pack_start(m_pause);

        m_clear.set_icon_name("edit-clear-all-symbolic");
        m_clear.set_tooltip_text("Clear the chart");
        m_clear.signal_clicked().connect([this] {
            m_series.clear();
            m_area.queue_draw();
        });
        m_header.pack_start(m_clear);

        // === EXAMPLE 1 ===
        // The drawing area. set_draw_func registers the function that paints.
        // It receives the Cairo context and the current size, so the chart
        // fits whatever size the window has.
        m_area.set_content_height(200);
        m_area.set_hexpand(true);
        m_area.set_vexpand(true);
        m_area.set_draw_func(sigc::mem_fun(*this, &ChartWindow::draw));

        m_value.add_css_class("card-title");
        m_value.set_halign(Gtk::Align::START);

        m_card.add_css_class("card");
        m_card.append(m_value);
        m_card.append(m_area);
        m_card.set_margin(18);
        set_child(m_card);

        // === EXAMPLE 2 ===
        // A timer. Glib::signal_timeout calls the function again and again
        // until it returns false or the connection is disconnected.
        for (int i = 0; i < 40; ++i) {
            add_sample();
        }
        m_timer = Glib::signal_timeout().connect(
            sigc::mem_fun(*this, &ChartWindow::on_tick), 250);
    }

    ~ChartWindow() override { m_timer.disconnect(); }

private:
    bool on_tick()
    {
        add_sample();
        return true; // true: keep the timer running
    }

    void toggle_running()
    {
        if (m_timer.connected()) {
            m_timer.disconnect();
            m_pause.set_icon_name("media-playback-start-symbolic");
        } else {
            m_timer = Glib::signal_timeout().connect(
                sigc::mem_fun(*this, &ChartWindow::on_tick), 250);
            m_pause.set_icon_name("media-playback-pause-symbolic");
        }
    }

    // A made-up measurement: a wave with a little noise.
    void add_sample()
    {
        m_phase += 0.2;
        std::uniform_real_distribution<double> noise(-6.0, 6.0);
        const double value = 55.0 + 30.0 * std::sin(m_phase) + noise(m_rng);
        m_series.push(value);
        m_value.set_label(std::format("Current value: {:.1f}", value));
        m_area.queue_draw(); // ask GTK to call draw() again
    }

    // === EXAMPLE 3 ===
    // The drawing itself. Cairo works like a pen: move_to and line_to build a
    // path, stroke draws it. Colours come from the widget, so the chart is
    // readable in light and dark mode.
    void draw(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
    {
        constexpr double left = 44.0;
        constexpr double right = 8.0;
        constexpr double top = 8.0;
        constexpr double bottom = 8.0;

        const Gdk::RGBA text = m_area.get_color();
        const Gdk::RGBA accent = tutorial::accent_color(); // follows the colour theme
        const double plot_w = width - left - right;
        const double plot_h = height - top - bottom;
        if (plot_w <= 0 || plot_h <= 0) {
            return;
        }

        const auto& values = m_series.values();
        const double highest = values.empty() ? 1.0 : *std::ranges::max_element(values);
        const double axis_max = chart::nice_ceiling(highest);

        // Grid lines and labels: four steps from 0 to axis_max.
        cr->set_line_width(1.0);
        cr->set_font_size(12.0);
        for (int step = 0; step <= 4; ++step) {
            const double y = top + plot_h - plot_h * step / 4.0;
            cr->set_source_rgba(text.get_red(), text.get_green(), text.get_blue(), 0.15);
            cr->move_to(left, y);
            cr->line_to(left + plot_w, y);
            cr->stroke();

            cr->set_source_rgba(text.get_red(), text.get_green(), text.get_blue(), 0.7);
            cr->move_to(4.0, y + 4.0);
            cr->show_text(std::format("{:g}", axis_max * step / 4.0));
        }

        if (values.size() < 2) {
            return;
        }

        // Map a value to a point: x spreads over the capacity, y over 0..axis_max.
        const double dx = plot_w / static_cast<double>(m_series.capacity() - 1);
        const double first_x = left + plot_w - dx * static_cast<double>(values.size() - 1);
        auto point_y = [&](double v) { return top + plot_h - plot_h * v / axis_max; };

        // A soft area under the line, then the line itself.
        cr->move_to(first_x, top + plot_h);
        for (std::size_t i = 0; i < values.size(); ++i) {
            cr->line_to(first_x + dx * static_cast<double>(i), point_y(values[i]));
        }
        cr->line_to(first_x + dx * static_cast<double>(values.size() - 1), top + plot_h);
        cr->close_path();
        cr->set_source_rgba(accent.get_red(), accent.get_green(), accent.get_blue(), 0.18);
        cr->fill();

        cr->set_line_width(2.5);
        cr->set_line_join(Cairo::Context::LineJoin::ROUND);
        cr->set_source_rgb(accent.get_red(), accent.get_green(), accent.get_blue());
        for (std::size_t i = 0; i < values.size(); ++i) {
            const double x = first_x + dx * static_cast<double>(i);
            if (i == 0) {
                cr->move_to(x, point_y(values[i]));
            } else {
                cr->line_to(x, point_y(values[i]));
            }
        }
        cr->stroke();
    }

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    tutorial::ThemePicker m_theme_picker;
    Gtk::Button m_pause;
    Gtk::Button m_clear;
    Gtk::Box m_card{Gtk::Orientation::VERTICAL, 12};
    Gtk::Label m_value;
    Gtk::DrawingArea m_area;

    chart::Series m_series{60};
    std::mt19937 m_rng{7};
    double m_phase = 0.0;
    sigc::connection m_timer;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.chart");
    return app->make_window_and_run<ChartWindow>(argc, argv);
}
```

### `chart_data_test.cpp`

```cpp
// Tests for chart_data.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <cmath>
#include <print>
#include <string>

#include "chart_data.hpp"

static int failures = 0;

static void expect(const std::string& what, double got, double want)
{
    if (std::fabs(got - want) > 1e-9) {
        std::println("FAIL {}: got {}, want {}", what, got, want);
        ++failures;
    }
}

int main()
{
    chart::Series series(3);
    expect("empty", static_cast<double>(series.values().size()), 0);

    series.push(1);
    series.push(2);
    expect("two values", static_cast<double>(series.values().size()), 2);

    series.push(3);
    series.push(4);
    expect("capacity is kept", static_cast<double>(series.values().size()), 3);
    expect("oldest value dropped", series.values().front(), 2);
    expect("newest value last", series.values().back(), 4);

    series.clear();
    expect("clear", static_cast<double>(series.values().size()), 0);

    expect("ceiling 73", chart::nice_ceiling(73), 100);
    expect("ceiling 42", chart::nice_ceiling(42), 50);
    expect("ceiling 8", chart::nice_ceiling(8), 10);
    expect("ceiling 100", chart::nice_ceiling(100), 100);
    expect("ceiling 101", chart::nice_ceiling(101), 200);
    expect("ceiling 0.3", chart::nice_ceiling(0.3), 0.5);
    expect("ceiling zero", chart::nice_ceiling(0), 1);
    expect("ceiling negative", chart::nice_ceiling(-5), 1);

    if (failures == 0) {
        std::println("chart_data_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
```

### `chart_data.hpp`

```cpp
// The data behind the chart. No GTK code here, so it can be tested
// without a window (see chart_data_test.cpp).
#pragma once

#include <cmath>
#include <cstddef>
#include <deque>

namespace chart {

// A list of the newest values. When it is full, the oldest value is dropped.
class Series {
public:
    explicit Series(std::size_t capacity) : m_capacity(capacity) {}

    void push(double value)
    {
        m_values.push_back(value);
        if (m_values.size() > m_capacity) {
            m_values.pop_front();
        }
    }

    void clear() { m_values.clear(); }

    const std::deque<double>& values() const { return m_values; }
    std::size_t capacity() const { return m_capacity; }

private:
    std::size_t m_capacity;
    std::deque<double> m_values;
};

// Rounds a value up to a "nice" axis limit: 1, 2 or 5 times a power of ten.
// Example: 73 gives 100, 42 gives 50, 0.3 gives 0.5. Zero or less gives 1.
inline double nice_ceiling(double value)
{
    if (value <= 0.0) {
        return 1.0;
    }
    const double base = std::pow(10.0, std::floor(std::log10(value)));
    const double factor = value / base;
    const double nice = factor <= 1.0 ? 1.0 : factor <= 2.0 ? 2.0 : factor <= 5.0 ? 5.0 : 10.0;
    return nice * base;
}

} // namespace chart
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(custom_drawing LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(custom_drawing main.cpp chart_data.hpp)

# The data of the chart does not need a window, so it has its own test.
add_tutorial_test(chart_data_test chart_data_test.cpp)
```

## Explanation

**DrawingArea.** `Gtk::DrawingArea` is an empty widget. With `set_draw_func` you give
it a function that paints it. GTK calls this function when the widget must be
drawn: at the start, after a resize, and after `queue_draw()`. The function gets a
Cairo context and the current width and height, so it never has to remember the
window size.

**Never draw outside the draw function.** To change what is shown, change your data
and call `queue_draw()`. GTK then calls the draw function at the next frame.

**Cairo.** A Cairo context works like a pen. You build a *path* with `move_to`,
`line_to` and `close_path`, and then `stroke` draws its outline or `fill` fills it.
The colour is set before with `set_source_rgb` or `set_source_rgba`. Pixels are
counted from the top left corner, so the y value is turned around: `top + plot_h - ...`.

**Colours.** `get_color()` returns the text colour of the widget from the current
theme. The grid lines and labels use it with some transparency, so they are dark on
a light theme and light on a dark theme. The accent colour of the line comes from
`tutorial::accent_color()`, so it follows the colour theme (see example 07). CSS cannot
change what Cairo draws, so the window connects to `tutorial::signal_theme_changed()`
and calls `queue_draw()` to paint the chart again after a theme change.

**Timer.** `Glib::signal_timeout().connect(slot, 250)` calls a function every 250
milliseconds as long as it returns `true`. The returned `sigc::connection` can be
disconnected, which is how the pause button works. The destructor disconnects
the timer too, so no tick can arrive after the window is gone.

**Data.** `chart::Series` keeps the newest 60 values. `chart::nice_ceiling` rounds
the highest value up to 1, 2 or 5 times a power of ten, so the axis shows round
numbers. Both are plain C++ without GTK and are tested by `chart_data_test.cpp`.

## Reference

- Headers: `<gtkmm.h>`, `<algorithm>`, `<cmath>`, `<cstddef>`, `<deque>`, `<format>`,
  `<random>`
- C++ standard: C++23 (`std::ranges::max_element`, `std::format`)
- GTK classes: `Gtk::DrawingArea`, `Gtk::Widget::get_color`, `Gdk::RGBA`,
  `Cairo::Context`, `Glib::signal_timeout`, `sigc::connection`
- Testing: CTest
