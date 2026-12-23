# 04 - Input widgets

## Goal

Collect input from the user. A registration form shows the common input
widgets: `Entry`, `PasswordEntry`, `SpinButton`, `DropDown`, radio buttons and
`Switch`. Errors appear below the field, and the Register button is only
available when every field is valid.

## Screenshot

![Registration form](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 04_input_widgets -B build/04_input_widgets
cmake --build build/04_input_widgets
./build/04_input_widgets/input_widgets
ctest --test-dir build/04_input_widgets
```

## Code

### `main.cpp`

```cpp
// ============================================================
// 04 - Input widgets
//
// A registration form with the most common input widgets: Entry,
// PasswordEntry, SpinButton, DropDown, radio buttons (CheckButton
// in a group) and Switch. The rules are in validation.hpp.
// The Register button only works when every field is valid.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <print>
#include <string>

#include "style.hpp"
#include "validation.hpp"

class FormWindow : public Gtk::ApplicationWindow {
public:
    FormWindow()
    {
        tutorial::load_style();

        set_title("Registration");
        set_default_size(420, 640);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Entry for one line of text. The placeholder is shown while empty.
        // The "changed" signal fires after every key press.
        m_username.set_placeholder_text("anna_01");
        m_username.signal_changed().connect([this] { update(); });
        m_email.set_placeholder_text("name@example.org");
        m_email.signal_changed().connect([this] { update(); });

        // === EXAMPLE 2 ===
        // PasswordEntry hides the text and can show it again with an icon.
        m_password.set_show_peek_icon(true);
        m_password.signal_changed().connect([this] { update(); });

        // === EXAMPLE 3 ===
        // SpinButton for numbers: lower, upper, step.
        m_age.set_adjustment(Gtk::Adjustment::create(18, 0, 120, 1, 10));
        m_age.signal_value_changed().connect([this] { update(); });

        // === EXAMPLE 4 ===
        // DropDown shows one choice from a list. Gtk::StringList is the list.
        m_countries = Gtk::StringList::create({"Austria", "Brazil", "Canada", "Japan", "Kenya"});
        m_country.set_model(m_countries);

        // === EXAMPLE 5 ===
        // Radio buttons are CheckButtons that share a group.
        m_plan_pro.set_group(m_plan_free);
        m_plan_free.set_active();
        m_plan_row.append(m_plan_free);
        m_plan_row.append(m_plan_pro);

        // === EXAMPLE 6 ===
        // Switch is an on/off setting. "active" is a property, and
        // property_active().signal_changed() reports changes.
        m_terms_row.append(m_terms_label);
        m_terms_row.append(m_terms);
        m_terms_label.set_hexpand(true);
        m_terms_label.set_halign(Gtk::Align::START);
        m_terms.property_active().signal_changed().connect([this] { update(); });

        m_register.set_label("Register");
        m_register.add_css_class("suggested-action");
        m_register.signal_clicked().connect(sigc::mem_fun(*this, &FormWindow::on_register));
        m_header.pack_end(m_register);

        // Build the form: one block per field (title, widget, message).
        add_field("Username", m_username, &m_username_error);
        add_field("Email", m_email, &m_email_error);
        add_field("Password", m_password, &m_password_error);
        add_field("Age", m_age, &m_age_error);
        add_field("Country", m_country);
        add_field("Plan", m_plan_row);
        m_form.append(m_terms_row);

        m_result.add_css_class("dim");
        m_result.set_wrap(true);
        m_result.set_halign(Gtk::Align::START);
        m_form.append(m_result);

        m_card.add_css_class("card");
        m_card.append(m_form);
        m_card.set_margin(18);
        m_scroll.set_child(m_card);
        m_scroll.set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
        set_child(m_scroll);

        update();
    }

private:
    // Adds a title, the widget and (optionally) a label for the error message.
    void add_field(const std::string& title, Gtk::Widget& widget, Gtk::Label* error = nullptr)
    {
        auto* label = Gtk::make_managed<Gtk::Label>(title);
        label->set_halign(Gtk::Align::START);
        label->add_css_class("card-title");
        m_form.append(*label);
        m_form.append(widget);
        if (error != nullptr) {
            error->set_halign(Gtk::Align::START);
            error->set_wrap(true);
            error->add_css_class("error");
            m_form.append(*error);
        }
    }

    // Shows or hides one message. An empty field shows no message yet,
    // but it still counts as invalid.
    static bool show(Gtk::Label& label, const std::string& message, bool touched)
    {
        label.set_label(message);
        label.set_visible(touched && !message.empty());
        return message.empty();
    }

    // Runs after every change and decides if Register is available.
    void update()
    {
        const std::string username = m_username.get_text();
        const std::string email = m_email.get_text();
        const std::string password = m_password.get_text();

        bool ok = true;
        ok &= show(m_username_error, form::check_username(username), !username.empty());
        ok &= show(m_email_error, form::check_email(email), !email.empty());
        ok &= show(m_password_error, form::check_password(password), !password.empty());
        ok &= show(m_age_error, form::check_age(m_age.get_value_as_int()), true);
        ok &= m_terms.get_active();

        m_register.set_sensitive(ok);
        m_result.set_label(ok ? "Everything looks good." : "Fill in all fields and accept the terms.");
    }

    void on_register()
    {
        const std::string country = m_countries->get_string(m_country.get_selected());
        const std::string plan = m_plan_pro.get_active() ? "Pro" : "Free";
        const std::string text = std::format("Welcome, {}! Country: {}, plan: {}.",
                                             std::string(m_username.get_text()), country, plan);
        m_result.set_label(text);
        std::println("{}", text);
    }

    Gtk::HeaderBar m_header;
    Gtk::Button m_register;
    Gtk::ScrolledWindow m_scroll;
    Gtk::Box m_card{Gtk::Orientation::VERTICAL};
    Gtk::Box m_form{Gtk::Orientation::VERTICAL, 6};

    Gtk::Entry m_username;
    Gtk::Entry m_email;
    Gtk::PasswordEntry m_password;
    Gtk::SpinButton m_age;
    Glib::RefPtr<Gtk::StringList> m_countries;
    Gtk::DropDown m_country;
    Gtk::Box m_plan_row{Gtk::Orientation::HORIZONTAL, 18};
    Gtk::CheckButton m_plan_free{"Free"};
    Gtk::CheckButton m_plan_pro{"Pro"};
    Gtk::Box m_terms_row{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Label m_terms_label{"I accept the terms"};
    Gtk::Switch m_terms;

    Gtk::Label m_username_error;
    Gtk::Label m_email_error;
    Gtk::Label m_password_error;
    Gtk::Label m_age_error;
    Gtk::Label m_result;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.inputwidgets");
    return app->make_window_and_run<FormWindow>(argc, argv);
}
```

### `validation_test.cpp`

```cpp
// Tests for validation.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <print>
#include <string>

#include "validation.hpp"

static int failures = 0;

static void expect(const std::string& what, const std::string& got, bool should_be_valid)
{
    if (got.empty() != should_be_valid) {
        std::println("FAIL {}: message was '{}'", what, got);
        ++failures;
    }
}

int main()
{
    expect("username ok", form::check_username("anna_01"), true);
    expect("username short", form::check_username("ab"), false);
    expect("username long", form::check_username("abcdefghijklmnopqrstuvwxyz"), false);
    expect("username space", form::check_username("anna 01"), false);
    expect("username symbol", form::check_username("anna!"), false);

    expect("email ok", form::check_email("anna@example.org"), true);
    expect("email no at", form::check_email("anna.example.org"), false);
    expect("email two at", form::check_email("a@b@example.org"), false);
    expect("email no local part", form::check_email("@example.org"), false);
    expect("email no dot", form::check_email("anna@example"), false);
    expect("email dot last", form::check_email("anna@example."), false);
    expect("email dot first", form::check_email("anna@.org"), false);
    expect("email space", form::check_email("an na@example.org"), false);
    expect("email empty", form::check_email(""), false);

    expect("password ok", form::check_password("secret42x"), true);
    expect("password short", form::check_password("abc123"), false);
    expect("password no digit", form::check_password("onlyletters"), false);
    expect("password no letter", form::check_password("123456789"), false);

    expect("age ok", form::check_age(18), true);
    expect("age too young", form::check_age(17), false);

    if (failures == 0) {
        std::println("validation_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
```

### `validation.hpp`

```cpp
// Validation rules for the registration form. No GTK code here, so the
// rules can be tested without a window (see validation_test.cpp).
// Every function returns an empty string when the value is fine,
// otherwise the message that is shown to the user.
#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace form {

inline std::string check_username(std::string_view name)
{
    if (name.size() < 3 || name.size() > 20) {
        return "Use 3 to 20 characters.";
    }
    const bool allowed = std::ranges::all_of(name, [](unsigned char c) {
        return std::isalnum(c) != 0 || c == '_';
    });
    return allowed ? "" : "Use only letters, digits and underscores.";
}

inline std::string check_email(std::string_view email)
{
    const auto at = email.find('@');
    if (at == std::string_view::npos || at == 0 || email.find('@', at + 1) != std::string_view::npos) {
        return "Enter an address like name@example.org.";
    }
    const auto domain = email.substr(at + 1);
    const auto dot = domain.find('.');
    const bool has_space = email.find(' ') != std::string_view::npos;
    if (has_space || dot == std::string_view::npos || dot == 0 || domain.back() == '.') {
        return "Enter an address like name@example.org.";
    }
    return "";
}

inline std::string check_password(std::string_view password)
{
    if (password.size() < 8) {
        return "Use at least 8 characters.";
    }
    const bool letter = std::ranges::any_of(password, [](unsigned char c) { return std::isalpha(c) != 0; });
    const bool digit = std::ranges::any_of(password, [](unsigned char c) { return std::isdigit(c) != 0; });
    return (letter && digit) ? "" : "Use letters and digits.";
}

inline std::string check_age(int age)
{
    return age >= 18 ? "" : "You must be at least 18.";
}

} // namespace form
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(input_widgets LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

enable_testing()

add_tutorial_example(input_widgets main.cpp validation.hpp)

# The validation rules do not need a window, so they have their own test.
add_tutorial_test(validation_test validation_test.cpp)
```

## Explanation

**One signal per widget kind.** Every input widget reports changes in its own
way: `Entry` and `PasswordEntry` emit `changed`, `SpinButton` emits
`value_changed`, a `CheckButton` emits `toggled`, and a `Switch` or `DropDown`
has properties (`active`, `selected`) whose `signal_changed` you can connect.
This form connects all of them to one function, `update()`, which looks at all
fields and decides what to show. That is simpler than reacting to each field
separately.

**Reading values.** `get_text()` returns the text of an entry,
`get_value_as_int()` the number of a spin button, `get_active()` the state of a
check button or switch, and `get_selected()` the index of the drop down choice.
`Gtk::StringList` holds the strings of the drop down; `get_string(index)` gives
the text back.

**Radio buttons.** GTK 4 has no separate radio class. Buttons become a radio
group with `set_group`, and only one of them is active at a time.

**Validation.** The rules are plain functions in `validation.hpp`. Each one
returns an empty string for a good value, or the message for the user. They
need no window, so `validation_test.cpp` can check them with CTest. The window
only decides where the messages go. A field that is still empty shows no
message yet, but it counts as invalid, so the user is not scolded before typing.

**Layout.** Each field is a small vertical block: title, widget, message. The
whole form sits in a `ScrolledWindow` with a vertical scroll bar only, so a
small window scrolls instead of cutting the form. Entries expand to the
available width.

**Style.** The message labels use the CSS class `error`, which GTK draws in a
readable red in both light and dark mode.

## Reference

- Headers: `<gtkmm.h>`, `<algorithm>`, `<cctype>`, `<format>`, `<print>`,
  `<string>`, `<string_view>`
- C++ standard: C++23 (`std::ranges::all_of`, `std::string_view`, `std::format`)
- GTK classes: `Gtk::Entry`, `Gtk::PasswordEntry`, `Gtk::SpinButton`,
  `Gtk::Adjustment`, `Gtk::DropDown`, `Gtk::StringList`, `Gtk::CheckButton`,
  `Gtk::Switch`, `Gtk::ScrolledWindow`, `Gtk::Label`
- Testing: CTest
