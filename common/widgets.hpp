// Small helpers for widgets that gtkmm does not offer directly.
#pragma once

#include <gtkmm.h>

namespace tutorial {

// A button with a symbolic icon and a text next to it.
// (Button::set_icon_name replaces the text, so we build the content.)
inline void set_icon_and_label(Gtk::Button& button, const Glib::ustring& icon_name,
                               const Glib::ustring& text)
{
    auto* content = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 6);
    content->set_halign(Gtk::Align::CENTER);
    content->append(*Gtk::make_managed<Gtk::Image>(Gio::ThemedIcon::create(icon_name)));
    content->append(*Gtk::make_managed<Gtk::Label>(text));
    button.set_child(*content);
}

} // namespace tutorial
