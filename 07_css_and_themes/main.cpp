// ============================================================
// 07 - CSS and themes
//
// GTK draws widgets with CSS. This example shows a gallery of
// widgets and four ways to change their look: the dark mode
// switch (common/theme_switch.hpp), a list of colour themes
// (common/theme_picker.hpp), CSS classes on widgets, and a CSS
// provider that is replaced while the program runs.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <string>

#include "style.hpp"
#include "theme_picker.hpp"
#include "theme_switch.hpp"

class ThemeWindow : public Gtk::ApplicationWindow {
public:
    ThemeWindow()
    {
        tutorial::load_style();

        set_title("CSS and Themes");
        set_default_size(560, 600);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Light and dark mode: one switch in the header bar.
        m_header.pack_end(m_theme_switch);

        // === EXAMPLE 2 ===
        // Colour themes: a drop-down list with 14 themes. Choosing one calls
        // tutorial::set_theme(), which builds the CSS for that theme from the
        // template in common/style.css and loads it. All windows change at
        // once. This window has no code for colours at all.
        m_header.pack_end(m_theme_picker);

        // === EXAMPLE 3 ===
        // CSS classes. A class is just a name on a widget. The style sheet
        // decides what the name looks like, so the code stays free of colours.
        // "card", "dim" and "tag" are defined in common/style.css;
        // "suggested-action" and "destructive-action" come from GTK itself.
        m_title.set_label("Widget gallery");
        m_title.add_css_class("title-2");
        m_title.set_halign(Gtk::Align::START);

        m_normal.set_label("Normal");
        m_primary.set_label("Suggested");
        m_primary.add_css_class("suggested-action");
        m_danger.set_label("Destructive");
        m_danger.add_css_class("destructive-action");
        m_buttons.append(m_normal);
        m_buttons.append(m_primary);
        m_buttons.append(m_danger);

        m_entry.set_text("A text entry");
        m_check.set_label("A check button");
        m_check.set_active(true);
        m_progress.set_fraction(0.6);

        for (const char* name : {"gtk", "cpp", "css"}) {
            auto* tag = Gtk::make_managed<Gtk::Label>(name);
            tag->add_css_class("tag");
            m_tags.append(*tag);
        }

        m_gallery.add_css_class("card");
        m_gallery.add_css_class("preview");
        m_gallery.append(m_buttons);
        m_gallery.append(m_entry);
        m_gallery.append(m_check);
        m_gallery.append(m_progress);
        m_gallery.append(m_tags);

        // === EXAMPLE 4 ===
        // A CSS provider can be replaced at run time. Every change of the
        // slider writes a new rule and loads it. Only the widgets with
        // the class "preview" are affected.
        m_size_label.set_label("Text size");
        m_size_label.set_halign(Gtk::Align::START);
        m_size.set_range(10, 22);
        m_size.set_increments(1, 2);
        m_size.set_value(14);
        m_size.set_hexpand(true);
        m_size.signal_value_changed().connect([this] { apply_text_size(); });

        m_size_row.append(m_size_label);
        m_size_row.append(m_size);

        m_provider = Gtk::CssProvider::create();
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(), m_provider, GTK_STYLE_PROVIDER_PRIORITY_USER);
        apply_text_size();

        m_hint.set_label("Try the themes, the moon switch and the slider in the header bar.");
        m_hint.set_wrap(true);
        m_hint.set_halign(Gtk::Align::START);
        m_hint.add_css_class("dim");

        m_content.set_margin(18);
        m_content.append(m_title);
        m_content.append(m_gallery);
        m_content.append(m_size_row);
        m_content.append(m_hint);

        m_scroll.set_child(m_content);
        m_scroll.set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
        set_child(m_scroll);
    }

private:
    void apply_text_size()
    {
        const auto css = std::format(".preview {{ font-size: {}px; }}", static_cast<int>(m_size.get_value()));
        m_provider->load_from_data(css);
    }

    Gtk::HeaderBar m_header;
    tutorial::ThemeSwitch m_theme_switch;
    tutorial::ThemePicker m_theme_picker;

    Gtk::ScrolledWindow m_scroll;
    Gtk::Box m_content{Gtk::Orientation::VERTICAL, 12};
    Gtk::Label m_title;
    Gtk::Box m_gallery{Gtk::Orientation::VERTICAL, 12};
    Gtk::Box m_buttons{Gtk::Orientation::HORIZONTAL, 6};
    Gtk::Button m_normal;
    Gtk::Button m_primary;
    Gtk::Button m_danger;
    Gtk::Entry m_entry;
    Gtk::CheckButton m_check;
    Gtk::ProgressBar m_progress;
    Gtk::Box m_tags{Gtk::Orientation::HORIZONTAL, 6};

    Gtk::Box m_size_row{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Label m_size_label;
    Gtk::Scale m_size;
    Gtk::Label m_hint;
    Glib::RefPtr<Gtk::CssProvider> m_provider;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.themes");
    return app->make_window_and_run<ThemeWindow>(argc, argv);
}
