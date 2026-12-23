// ============================================================
// 09 - Threads
//
// THE RULE: only the main thread may touch widgets. GTK is not
// thread-safe. A second thread must never call set_label,
// set_fraction or any other widget function.
//
// So the slow work runs in a std::jthread, and the thread only
//   1. writes its progress into a std::atomic<int>, and
//   2. calls Glib::Dispatcher::emit(), which wakes up the main thread.
// The main thread then reads the number and updates the widgets.
// ============================================================

#include <gtkmm.h>

#include <atomic>
#include <chrono>
#include <format>
#include <print>
#include <stop_token>
#include <thread>

#include "style.hpp"
#include "theme_switch.hpp"
#include "widgets.hpp"

class WorkWindow : public Gtk::ApplicationWindow {
public:
    WorkWindow()
    {
        tutorial::load_style();

        set_title("Background Work");
        set_default_size(460, 360);
        set_titlebar(m_header);
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 1 ===
        // The dispatcher is created here, in the main thread, and its handler
        // runs in the main thread. emit() is the only call that another
        // thread may make on it.
        m_dispatcher.connect(sigc::mem_fun(*this, &WorkWindow::on_progress));

        tutorial::set_icon_and_label(m_start, "media-playback-start-symbolic", "Start");
        m_start.add_css_class("suggested-action");
        m_start.signal_clicked().connect(sigc::mem_fun(*this, &WorkWindow::on_start));

        tutorial::set_icon_and_label(m_cancel, "process-stop-symbolic", "Cancel");
        m_cancel.set_sensitive(false);
        m_cancel.signal_clicked().connect(sigc::mem_fun(*this, &WorkWindow::on_cancel));

        m_buttons.set_halign(Gtk::Align::CENTER);
        m_buttons.append(m_start);
        m_buttons.append(m_cancel);

        m_progress.set_show_text(true);
        m_status.set_label("Ready.");
        m_status.add_css_class("dim");

        // === EXAMPLE 2 ===
        // Proof that the window stays responsive: this button works
        // while the thread is busy.
        m_click.set_label("Click me while it works: 0");
        m_click.signal_clicked().connect([this] {
            ++m_clicks;
            m_click.set_label(std::format("Click me while it works: {}", m_clicks));
        });

        m_card.add_css_class("card");
        m_card.append(m_progress);
        m_card.append(m_status);
        m_card.append(m_buttons);
        m_card.append(m_click);
        m_card.set_halign(Gtk::Align::FILL);
        m_card.set_valign(Gtk::Align::CENTER);
        m_card.set_margin(18);
        set_child(m_card);
    }

private:
    // === EXAMPLE 3 ===
    // Start: a new jthread gets a std::stop_token as its first argument.
    // The lambda runs in the other thread. It must not touch any widget.
    void on_start()
    {
        m_percent = 0;
        m_running = true;
        m_start.set_sensitive(false);
        m_cancel.set_sensitive(true);
        m_status.set_label("Working...");
        m_progress.set_fraction(0.0);

        m_worker = std::jthread([this](std::stop_token stop) { work(stop); });
    }

    // Cancel: ask the thread to stop. It looks at the token regularly.
    void on_cancel()
    {
        m_worker.request_stop();
        m_cancel.set_sensitive(false);
    }

    // Runs in the worker thread. The sleep stands for slow work.
    void work(std::stop_token stop)
    {
        for (int percent = 1; percent <= 100; ++percent) {
            if (stop.stop_requested()) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(60));
            m_percent = percent;      // share the number ...
            m_dispatcher.emit();      // ... and wake up the main thread
        }
        m_running = false;
        m_dispatcher.emit();
    }

    // === EXAMPLE 4 ===
    // Runs in the main thread after every emit(). Here it is safe to
    // use widgets. Several emits in a row may arrive as one call,
    // which is fine because we always read the newest value.
    void on_progress()
    {
        const int percent = m_percent;
        m_progress.set_fraction(percent / 100.0);
        if (m_running || m_start.get_sensitive()) {
            return; // still working, or the end was already handled
        }
        m_start.set_sensitive(true);
        m_cancel.set_sensitive(false);
        m_status.set_label(percent == 100 ? "Done." : std::format("Cancelled at {} %.", percent));
        std::println("Worker finished at {} %", percent);
    }

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    Gtk::Box m_card{Gtk::Orientation::VERTICAL, 12};
    Gtk::ProgressBar m_progress;
    Gtk::Label m_status;
    Gtk::Box m_buttons{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Button m_start;
    Gtk::Button m_cancel;
    Gtk::Button m_click;
    int m_clicks = 0;

    Glib::Dispatcher m_dispatcher;
    std::atomic<int> m_percent{0};
    std::atomic<bool> m_running{false};

    // === EXAMPLE 5 ===
    // The thread is the LAST member. Members are destroyed in reverse order,
    // so the thread is stopped and joined first, while the dispatcher and the
    // atomics it uses still exist. A jthread requests a stop and joins in its
    // destructor, so closing the window while the work runs is safe.
    std::jthread m_worker;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.threads");
    return app->make_window_and_run<WorkWindow>(argc, argv);
}
