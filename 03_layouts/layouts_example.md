# 03 - Layouts

## Goal

Arrange widgets. A calculator keypad uses `Gtk::Box` to stack the display and
the keys, and `Gtk::Grid` to place the keys in rows and columns. The
calculation is a small class without any GTK code, so it has a unit test.

## Screenshot

![Calculator](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 03_layouts -B build/03_layouts
cmake --build build/03_layouts
./build/03_layouts/layouts
ctest --test-dir build/03_layouts
```

## Code

### `main.cpp`

```cpp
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
```

### `calculator_test.cpp`

```cpp
// Tests for calculator.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <clocale>
#include <print>
#include <string>

#include "calculator.hpp"

static int failures = 0;

static void expect(const std::string& what, const std::string& got, const std::string& want)
{
    if (got != want) {
        std::println("FAIL {}: got '{}', want '{}'", what, got, want);
        ++failures;
    }
}

// Presses a list of keys. Digits and '.' are numbers; + - * / are operators;
// '=' is equals; 'c' clears; 'n' negates; 'b' is backspace.
static std::string keys(const std::string& sequence)
{
    calc::Calculator calculator;
    for (char key : sequence) {
        if (key >= '0' && key <= '9') {
            calculator.press_digit(key - '0');
        } else if (key == '.') {
            calculator.press_dot();
        } else if (key == '=') {
            calculator.press_equals();
        } else if (key == 'c') {
            calculator.clear();
        } else if (key == 'n') {
            calculator.negate();
        } else if (key == 'b') {
            calculator.backspace();
        } else {
            calculator.press_operator(key);
        }
    }
    return calculator.display();
}

int main()
{
    // A GTK program uses the locale of the user. With a German locale, the C
    // functions expect "0,5" instead of "0.5". The calculator must not care.
    // (If this locale is not installed, the call does nothing.)
    std::setlocale(LC_ALL, "de_DE.UTF-8");

    expect("start", keys(""), "0");
    expect("digits", keys("123"), "123");
    expect("no leading zero", keys("007"), "7");
    expect("add", keys("12+34="), "46");
    expect("subtract", keys("9-12="), "-3");
    expect("multiply", keys("6*7="), "42");
    expect("divide", keys("7/2="), "3.5");
    expect("decimal sum", keys("0.1+0.2="), "0.3");
    expect("chain", keys("2+3*4="), "20");
    expect("operator replaced", keys("5+*2="), "10");
    expect("result continues", keys("2+3=+4="), "9");
    expect("one dot only", keys("1.2.3"), "1.23");
    expect("dot first", keys("."), "0.");
    expect("divide by zero", keys("5/0="), "Error");
    expect("recover from error", keys("5/0=8"), "8");
    expect("negate", keys("5n"), "-5");
    expect("negate twice", keys("5nn"), "5");
    expect("backspace", keys("123b"), "12");
    expect("backspace to zero", keys("5b"), "0");
    expect("clear", keys("12+3c"), "0");

    if (failures == 0) {
        std::println("calculator_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
```

### `calculator.hpp`

```cpp
// The logic of a simple calculator. It has no GTK code,
// so it can be tested without a window (see calculator_test.cpp).
#pragma once

#include <charconv>
#include <format>
#include <string>

namespace calc {

class Calculator {
public:
    // The text that the display shows.
    const std::string& display() const { return m_text; }

    void press_digit(int digit)
    {
        if (m_error) {
            clear();
        }
        if (m_start_new) {
            m_text = std::to_string(digit);
            m_start_new = false;
        } else if (m_text == "0") {
            m_text = std::to_string(digit);
        } else if (m_text.size() < max_length) {
            m_text += std::to_string(digit);
        }
    }

    void press_dot()
    {
        if (m_error) {
            clear();
        }
        if (m_start_new) {
            m_text = "0.";
            m_start_new = false;
        } else if (m_text.find('.') == std::string::npos) {
            m_text += '.';
        }
    }

    // op is one of '+', '-', '*', '/'.
    void press_operator(char op)
    {
        if (m_error) {
            return;
        }
        if (m_op != 0 && !m_start_new) {
            apply();
        }
        m_acc = value();
        m_op = op;
        m_start_new = true;
    }

    void press_equals()
    {
        if (m_error || m_op == 0) {
            return;
        }
        apply();
        m_op = 0;
        m_start_new = true;
    }

    void negate()
    {
        if (m_error || m_text == "0") {
            return;
        }
        if (m_text.front() == '-') {
            m_text.erase(0, 1);
        } else {
            m_text.insert(0, "-");
        }
    }

    void backspace()
    {
        if (m_error || m_start_new) {
            return;
        }
        m_text.pop_back();
        if (m_text.empty() || m_text == "-") {
            m_text = "0";
        }
    }

    void clear()
    {
        m_text = "0";
        m_acc = 0.0;
        m_op = 0;
        m_start_new = true;
        m_error = false;
    }

private:
    static constexpr std::size_t max_length = 14;

    // std::from_chars always reads "0.5" with a dot. std::stod would use the
    // decimal separator of the user's locale and misread the text.
    double value() const
    {
        double result = 0.0;
        std::from_chars(m_text.data(), m_text.data() + m_text.size(), result);
        return result;
    }

    void apply()
    {
        const double rhs = value();
        switch (m_op) {
        case '+': m_acc += rhs; break;
        case '-': m_acc -= rhs; break;
        case '*': m_acc *= rhs; break;
        case '/':
            if (rhs == 0.0) {
                m_text = "Error";
                m_error = true;
                return;
            }
            m_acc /= rhs;
            break;
        default: break;
        }
        // "{:.10g}" keeps 10 significant digits, so 0.1 + 0.2 shows 0.3.
        m_text = std::format("{:.10g}", m_acc);
    }

    std::string m_text = "0";
    double m_acc = 0.0;
    char m_op = 0;
    bool m_start_new = true;
    bool m_error = false;
};

} // namespace calc
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(layouts LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(layouts main.cpp calculator.hpp)

# The calculator logic does not need a window, so it has its own test.
add_tutorial_test(calculator_test calculator_test.cpp)
```

## Explanation

**Box.** A `Gtk::Box` lines up its children in one direction. This example
uses a vertical box for the whole window (display above, keypad below). The
second constructor argument is the space between children: 12 pixels here.

**Grid.** `Gtk::Grid::attach(widget, column, row, width, height)` puts a widget
into a cell. A width of 2 lets the zero key use two columns. `set_row_homogeneous`
and `set_column_homogeneous` make all cells the same size, which gives the keypad
its tidy look.

**Growing with the window.** Widgets only grow when they are told to. The grid
has `set_vexpand(true)` and every key has `set_hexpand` and `set_vexpand`, so
the keys share all extra space. The display card does not expand and keeps its
height.

**make_managed.** `Gtk::make_managed<Gtk::Button>` creates a widget that is owned
by the container it is added to. That is why the 19 keys do not have to be
members of the window class.

**Separating logic and window.** `calc::Calculator` only handles text and numbers.
The window calls its functions and shows `display()`. Because there is no GTK
code in the header, `calculator_test.cpp` can test it in a normal program, which
CTest runs. The test uses `std::format("{:.10g}")` inside the calculator, so
`0.1 + 0.2` shows as `0.3` instead of `0.30000000000000004`.

**Style.** The classes `display`, `keypad` and `operator` are defined in
[common/style.css](../common/style.css). `suggested-action` is the accent colour
of the equals key.

**Numbers and the locale.** A GTK program uses the language settings of the user. With a
German locale, `std::stod("0.5")` stops at the dot, because it expects `0,5`. The calculator
reads numbers with `std::from_chars`, which always uses the dot, and writes them with
`std::format`, which also ignores the locale. The test switches to a German locale
to prove it.

## Reference

- Headers: `<gtkmm.h>`, `<format>`, `<functional>`, `<string>`, `<print>` (test)
- C++ standard: C++23
- GTK classes: `Gtk::Box`, `Gtk::Grid`, `Gtk::Button`, `Gtk::Label`,
  `Gtk::HeaderBar`, `Gtk::ApplicationWindow`, `Gtk::make_managed`
- Testing: CTest (`add_test`)
