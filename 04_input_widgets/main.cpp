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
