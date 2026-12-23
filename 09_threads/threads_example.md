# 09 - Threads

## Goal

Do slow work without freezing the window. A progress bar is driven by a
background thread. Start and Cancel buttons control it, the window stays
responsive while it runs, and closing the window in the middle of the work is
safe.

**Only the main thread may touch widgets. GTK is not thread-safe.**

A second thread must never call `set_label`, `set_fraction`, `set_sensitive` or any
other function of a widget. Doing so does not always fail at once. It may work a
hundred times and then crash or draw garbage. The thread may only do two things:
write a number into a `std::atomic`, and call `Glib::Dispatcher::emit()` to ask the
main thread to look at it.

## Screenshot

![Background work](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 09_threads -B build/09_threads
cmake --build build/09_threads
./build/09_threads/threads
```

## Code

### `main.cpp`

```cpp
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
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(threads LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(threads main.cpp)
```

## Explanation

**Why slow work in a button handler freezes the window.** GTK runs everything in
one loop in the main thread. The loop takes an event (a click, a key press, a
redraw request, a timer), calls the matching function, and only then takes the next
event. A button handler is such a function. If it needs five seconds, the loop is
stuck inside it for five seconds. Nothing is redrawn, no click is handled, the
progress bar does not move and the window manager may report that the program is
not responding. This is the code to avoid:

```cpp
// Wrong: the handler blocks the main loop.
void on_start()
{
    for (int i = 1; i <= 100; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        m_progress.set_fraction(i / 100.0); // not even drawn until the loop returns
    }
}
```

The fix is to move the work to another thread and return from the handler at once.

**std::jthread and std::stop_token.** A `std::jthread` starts a thread when it is
created. If the function takes a `std::stop_token` as its first parameter, the
thread gets the token of the jthread. `request_stop()` sets the token, and the
function looks at `stop.stop_requested()` regularly and ends early. The thread
checks the token every 60 ms, so a cancel takes effect almost at once.

**std::atomic.** The thread writes `m_percent` and the main thread reads it. Two
threads using one `int` without protection is a data race. `std::atomic<int>` makes
every read and write safe without a mutex. `m_running` is a second atomic that tells
the main thread whether the thread has ended.

**Glib::Dispatcher.** It is a signal that can be emitted from any thread but runs
its handler in the thread that created it. That is why it is created in the window
constructor, which runs in the main thread. `emit()` only wakes the main loop. The
handler `on_progress` then runs in the main loop and updates the widgets. If the
thread emits faster than the main thread handles, several emits may become one call.
That does not matter, because the handler always reads the newest value.

**Member order.** Members are destroyed in reverse order of their declaration. The
thread is declared last, so it is destroyed first: the destructor of `std::jthread`
requests a stop and waits until the thread has ended (it joins). While it ends, it
may still use `m_dispatcher` and the atomics, and they are still alive. If the thread
were declared first, it would be joined after the dispatcher was destroyed, which is a
crash waiting to happen. This is why closing the window while the work runs is safe.

**Starting again.** `on_start` assigns a new `std::jthread`. The old thread has
already ended, so this just replaces it. The Start button is disabled while the
thread runs.

## Reference

- Headers: `<gtkmm.h>`, `<atomic>`, `<chrono>`, `<format>`, `<print>`,
  `<stop_token>`, `<thread>`
- C++ standard: C++20 `std::jthread` and `std::stop_token`, C++23 `std::println`
- GTK classes: `Glib::Dispatcher`, `Gtk::ProgressBar`, `Gtk::Button`, `Gtk::Box`,
  `Gtk::Label`
- Shared helpers: `tutorial::set_icon_and_label` ([common/widgets.hpp](../common/widgets.hpp))
