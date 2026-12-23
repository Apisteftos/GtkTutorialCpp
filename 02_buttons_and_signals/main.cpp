// ============================================================
// 02 - Buttons and signals
//
// A click counter. A button emits the "clicked" signal and we
// connect a function to it. Two ways are shown: a member
// function (sigc::mem_fun) and a lambda.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <print>
#include <string>

#include "style.hpp"

class CounterWindow : public Gtk::ApplicationWindow {
public:
    CounterWindow()
    {
        tutorial::load_style();

        set_title("Click Counter");
        set_default_size(420, 360);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Buttons can show a symbolic icon from the system icon theme.
        // A tooltip tells the user what an icon button does.
        m_reset.set_icon_name("edit-undo-symbolic");
        m_reset.set_tooltip_text("Reset the counter");
        m_header.pack_end(m_reset);

        m_minus.set_icon_name("list-remove-symbolic");
        m_minus.set_tooltip_text("Subtract one");
        m_minus.add_css_class("circular");

        m_plus.set_icon_name("list-add-symbolic");
        m_plus.set_tooltip_text("Add one");
        m_plus.add_css_class("circular");
        m_plus.add_css_class("suggested-action");

        // === EXAMPLE 2 ===
        // Connect a member function to the "clicked" signal.
        // sigc::mem_fun binds the function to this object.
        m_plus.signal_clicked().connect(
            sigc::mem_fun(*this, &CounterWindow::on_plus_clicked));

        // === EXAMPLE 3 ===
        // A lambda is shorter when the handler is only one or two lines.
        m_minus.signal_clicked().connect([this] {
            --m_value;
            update_label();
        });
        m_reset.signal_clicked().connect([this] {
            m_value = 0;
            update_label();
        });

        // === EXAMPLE 4 ===
        // Layout: a card with the number, then a row with two buttons.
        m_count.add_css_class("big-number");
        m_hint.add_css_class("dim");

        m_buttons.set_halign(Gtk::Align::CENTER);
        m_buttons.append(m_minus);
        m_buttons.append(m_plus);

        m_card.add_css_class("card");
        m_card.append(m_count);
        m_card.append(m_hint);
        m_card.append(m_buttons);
        m_card.set_halign(Gtk::Align::CENTER);
        m_card.set_valign(Gtk::Align::CENTER);
        m_card.set_margin(18);
        set_child(m_card);

        update_label();
    }

private:
    void on_plus_clicked()
    {
        ++m_value;
        update_label();
    }

    // Writes the current value into the labels and the console.
    void update_label()
    {
        m_count.set_label(std::to_string(m_value));
        m_hint.set_label(std::format("Value: {}", m_value));
        std::println("Counter is now {}", m_value);
    }

    Gtk::HeaderBar m_header;
    Gtk::Box m_card{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_buttons{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Label m_count;
    Gtk::Label m_hint;
    Gtk::Button m_minus;
    Gtk::Button m_plus;
    Gtk::Button m_reset;
    int m_value = 0;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.counter");
    return app->make_window_and_run<CounterWindow>(argc, argv);
}
