// ============================================================
// 10 - Settings and packaging
//
// A small greeter that remembers its settings: dark mode, greeting,
// text size and window size. They are saved to a file when the window
// closes and loaded at the next start. The CMake file also installs
// the program, its icon and its desktop file, and builds a .deb package.
// The file format is in settings.hpp.
// ============================================================

#include <gtkmm.h>

#include <filesystem>
#include <format>
#include <print>
#include <string>

#include "settings.hpp"
#include "style.hpp"
#include "theme_switch.hpp"

class GreeterWindow : public Gtk::ApplicationWindow {
public:
    GreeterWindow()
    {
        tutorial::load_style();

        // === EXAMPLE 1 ===
        // Where to save: the user's config folder, in a folder of this program.
        // On Linux this is ~/.config unless XDG_CONFIG_HOME says otherwise.
        m_path = std::filesystem::path(Glib::get_user_config_dir()) / "gtktutorial-greeter" / "settings.conf";
        const app::Settings settings = app::load(m_path);

        set_title("Greeter");
        set_default_size(settings.width, settings.height);
        set_titlebar(m_header);
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 2 ===
        // Apply the loaded values to the widgets.
        m_theme_switch.set_dark(settings.dark);

        m_greeting_entry.set_text(settings.greeting);
        m_greeting_entry.signal_changed().connect([this] { update_preview(); });

        m_size.set_adjustment(Gtk::Adjustment::create(settings.text_size, app::min_text_size,
                                                      app::max_text_size, 1, 4));
        m_size.signal_value_changed().connect([this] { update_preview(); });

        m_preview.add_css_class("preview");
        m_preview.set_wrap(true);
        m_preview.set_vexpand(true);

        m_provider = Gtk::CssProvider::create();
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(), m_provider, GTK_STYLE_PROVIDER_PRIORITY_USER);

        // === EXAMPLE 3 ===
        // Save when the window is about to close. "false" at the end of
        // the handler lets GTK close the window as usual.
        signal_close_request().connect(
            [this] {
                save_settings();
                return false;
            },
            false);

        add_row("Greeting", m_greeting_entry);
        add_row("Text size", m_size);

        m_preview_card.add_css_class("card");
        m_preview_card.append(m_preview);

        m_note.set_label("Settings are saved when you close the window.");
        m_note.add_css_class("dim");
        m_note.set_halign(Gtk::Align::START);

        m_root.set_margin(18);
        m_root.append(m_form);
        m_root.append(m_preview_card);
        m_root.append(m_note);
        set_child(m_root);

        update_preview();
    }

private:
    void add_row(const std::string& title, Gtk::Widget& widget)
    {
        auto* label = Gtk::make_managed<Gtk::Label>(title);
        label->set_halign(Gtk::Align::START);
        label->add_css_class("card-title");
        m_form.append(*label);
        m_form.append(widget);
    }

    void update_preview()
    {
        m_preview.set_label(m_greeting_entry.get_text());
        m_provider->load_from_data(std::format(".preview {{ font-size: {}px; }}", m_size.get_value_as_int()));
    }

    void save_settings()
    {
        app::Settings settings;
        settings.dark = m_theme_switch.is_dark();
        settings.text_size = m_size.get_value_as_int();
        settings.greeting = m_greeting_entry.get_text();
        // The default size follows the size the user has given the window.
        get_default_size(settings.width, settings.height);
        if (!app::save(settings, m_path)) {
            std::println(stderr, "The settings could not be saved.");
        }
    }

    std::filesystem::path m_path;

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    Gtk::Box m_root{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_form{Gtk::Orientation::VERTICAL, 6};
    Gtk::Entry m_greeting_entry;
    Gtk::SpinButton m_size;
    Gtk::Box m_preview_card{Gtk::Orientation::VERTICAL};
    Gtk::Label m_preview;
    Gtk::Label m_note;
    Glib::RefPtr<Gtk::CssProvider> m_provider;
};

int main(int argc, char* argv[])
{
    // The application id is also the name of the icon and of the .desktop file.
    auto app = Gtk::Application::create("org.example.gtktutorial.greeter");
    return app->make_window_and_run<GreeterWindow>(argc, argv);
}
