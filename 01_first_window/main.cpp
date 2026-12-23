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
