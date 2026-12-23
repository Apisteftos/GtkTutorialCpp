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
