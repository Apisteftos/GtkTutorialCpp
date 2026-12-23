// Loads the shared style sheet (common/style.css) for the whole application.
// Every example calls tutorial::load_style() once, so the lesson code
// does not need any styling code of its own.
#pragma once

#include <gtkmm.h>

#include "style_css.hpp"

namespace tutorial {

inline void load_style()
{
    static bool loaded = false;
    if (loaded) {
        return;
    }
    loaded = true;

    auto provider = Gtk::CssProvider::create();
    provider->load_from_data(style_css);
    Gtk::StyleContext::add_provider_for_display(
        Gdk::Display::get_default(), provider,
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

} // namespace tutorial
