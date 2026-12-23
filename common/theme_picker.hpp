// A drop-down list with all colour themes for the header bar.
// Choosing an entry calls tutorial::set_theme(), which changes every window.
#pragma once

#include <gtkmm.h>

#include <string>
#include <string_view>
#include <vector>

#include "style.hpp"

namespace tutorial {

class ThemePicker : public Gtk::DropDown {
public:
    ThemePicker()
    {
        std::vector<Glib::ustring> names;
        for (const Theme& theme : themes) {
            names.emplace_back(std::string(theme.name));
        }
        set_model(Gtk::StringList::create(names));
        set_valign(Gtk::Align::CENTER);
        set_tooltip_text("Colour theme");

        show_current();
        signal_theme_changed().connect(sigc::mem_fun(*this, &ThemePicker::show_current));
        property_selected().signal_changed().connect([this] {
            const auto index = get_selected();
            if (index < themes.size()) {
                set_theme(themes[index].id);
            }
        });
    }

    // The id of the chosen theme, for example to save it.
    std::string theme_id() const { return std::string(current_theme().id); }

    // Chooses a theme by id, for example to restore a saved choice.
    void select_theme(std::string_view id) { set_theme(id); show_current(); }

private:
    void show_current()
    {
        for (std::size_t i = 0; i < themes.size(); ++i) {
            if (&themes[i] == &current_theme()) {
                set_selected(static_cast<guint>(i));
            }
        }
    }
};

} // namespace tutorial
