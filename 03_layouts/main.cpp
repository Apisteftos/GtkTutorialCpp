// ============================================================
// 03 - Layouts
//
// A calculator keypad. Gtk::Box stacks widgets in a row or a column,
// Gtk::Grid places them in rows and columns. The calculation itself
// is in calculator.hpp and does not know anything about GTK.
// ============================================================

#include <gtkmm.h>

#include <functional>
#include <string>

#include "calculator.hpp"
#include "style.hpp"

class CalculatorWindow : public Gtk::ApplicationWindow {
public:
    CalculatorWindow()
    {
        tutorial::load_style();

        set_title("Calculator");
        set_default_size(320, 440);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // A vertical Box: the display on top, the keypad below.
        // The grid is expanded, so it takes all extra space when
        // the window grows.
        m_display.set_halign(Gtk::Align::END);
        m_display.add_css_class("display");

        m_display_card.add_css_class("card");
        m_display_card.append(m_display);

        m_grid.set_row_spacing(6);
        m_grid.set_column_spacing(6);
        m_grid.set_row_homogeneous(true);
        m_grid.set_column_homogeneous(true);
        m_grid.set_vexpand(true);
        m_grid.add_css_class("keypad");

        m_root.set_margin(18);
        m_root.append(m_display_card);
        m_root.append(m_grid);
        set_child(m_root);

        // === EXAMPLE 2 ===
        // Gtk::Grid: attach(widget, column, row, width, height).
        // The zero key is two columns wide.
        add_key("C", 0, 0, [this] { m_calc.clear(); });
        add_key("⌫", 1, 0, [this] { m_calc.backspace(); });
        add_key("±", 2, 0, [this] { m_calc.negate(); });
        add_operator("÷", '/', 3, 0);

        add_digit(7, 0, 1);
        add_digit(8, 1, 1);
        add_digit(9, 2, 1);
        add_operator("×", '*', 3, 1);

        add_digit(4, 0, 2);
        add_digit(5, 1, 2);
        add_digit(6, 2, 2);
        add_operator("−", '-', 3, 2);

        add_digit(1, 0, 3);
        add_digit(2, 1, 3);
        add_digit(3, 2, 3);
        add_operator("+", '+', 3, 3);

        add_digit(0, 0, 4, 2);
        add_key(".", 2, 4, [this] { m_calc.press_dot(); });
        add_key("=", 3, 4, [this] { m_calc.press_equals(); }, "suggested-action");

        update_display();
    }

private:
    // === EXAMPLE 3 ===
    // Gtk::make_managed creates a widget that its parent owns,
    // so the keys do not need to be members of the window.
    void add_key(const std::string& label, int column, int row,
                 std::function<void()> action, const std::string& css_class = "",
                 int width = 1)
    {
        auto* button = Gtk::make_managed<Gtk::Button>(label);
        button->set_hexpand(true);
        button->set_vexpand(true);
        if (!css_class.empty()) {
            button->add_css_class(css_class);
        }
        button->signal_clicked().connect([this, action] {
            action();
            update_display();
        });
        m_grid.attach(*button, column, row, width, 1);
    }

    void add_digit(int digit, int column, int row, int width = 1)
    {
        add_key(std::to_string(digit), column, row,
                [this, digit] { m_calc.press_digit(digit); }, "", width);
    }

    void add_operator(const std::string& label, char op, int column, int row)
    {
        add_key(label, column, row, [this, op] { m_calc.press_operator(op); }, "operator");
    }

    void update_display() { m_display.set_label(m_calc.display()); }

    calc::Calculator m_calc;

    Gtk::HeaderBar m_header;
    Gtk::Box m_root{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_display_card{Gtk::Orientation::VERTICAL};
    Gtk::Label m_display;
    Gtk::Grid m_grid;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.layouts");
    return app->make_window_and_run<CalculatorWindow>(argc, argv);
}
