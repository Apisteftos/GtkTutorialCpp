// Loads the shared style sheet (common/style.css) for the whole application
// and keeps track of the active colour theme (see themes.hpp).
// Every example calls tutorial::load_style() once, so the lesson code
// does not need any styling code of its own.
#pragma once

#include <gtkmm.h>

#include <cstdlib>
#include <string>
#include <string_view>

#include "style_css.hpp"
#include "themes.hpp"

namespace tutorial {

namespace detail {

struct StyleState {
    Glib::RefPtr<Gtk::CssProvider> provider;
    const Theme* theme = &default_theme();
    sigc::signal<void()> changed;
};

inline StyleState& style_state()
{
    static StyleState state;
    return state;
}

} // namespace detail

// The theme that is active now.
inline const Theme& current_theme()
{
    return *detail::style_state().theme;
}

// Emitted after every theme change. Widgets that draw with Cairo connect
// to it and redraw, because CSS cannot change what they draw.
inline sigc::signal<void()>& signal_theme_changed()
{
    return detail::style_state().changed;
}

// The accent colour of the active theme, for drawing code.
inline Gdk::RGBA accent_color()
{
    return Gdk::RGBA(std::string(current_theme().accent));
}

// Loads the style sheet once. The environment variable GTKTUTORIAL_THEME
// can name a theme id for a run, for example "dracula" (used for screenshots).
inline void load_style()
{
    auto& state = detail::style_state();
    if (state.provider) {
        return;
    }

    bool from_environment = false;
    if (const char* wanted = std::getenv("GTKTUTORIAL_THEME")) {
        if (const Theme* theme = find_theme(wanted)) {
            state.theme = theme;
            from_environment = true;
        }
    }

    state.provider = Gtk::CssProvider::create();
    state.provider->load_from_data(make_css(*state.theme, style_css));
    Gtk::StyleContext::add_provider_for_display(
        Gdk::Display::get_default(), state.provider,
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    if (state.theme->has_palette) {
        Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(state.theme->dark);
    }
    if (from_environment) {
        // Widgets that were created before this call show the old theme.
        state.changed.emit();
    }
}

// Switches to another theme by id. Returns false for an unknown id.
// All windows of the program change at once, because the provider
// is registered for the whole display.
inline bool set_theme(std::string_view id)
{
    const Theme* theme = find_theme(id);
    if (!theme) {
        return false;
    }
    load_style();

    auto& state = detail::style_state();
    state.theme = theme;
    state.provider->load_from_data(make_css(*theme, style_css));
    if (theme->has_palette) {
        // A palette is either light or dark. GTK needs to know which one,
        // so that widgets without a rule of their own match.
        Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(theme->dark);
    }
    state.changed.emit();
    return true;
}

} // namespace tutorial
