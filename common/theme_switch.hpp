// A switch for the header bar that changes between light and dark mode.
// It is introduced in example 07 and reused by the later examples.
#pragma once

#include <gtkmm.h>

namespace tutorial {

class ThemeSwitch : public Gtk::Box {
public:
    ThemeSwitch() : Gtk::Box(Gtk::Orientation::HORIZONTAL, 6)
    {
        m_icon.set_from_icon_name("weather-clear-night-symbolic");
        m_switch.set_valign(Gtk::Align::CENTER);
        set_tooltip_text("Dark mode");
        append(m_icon);
        append(m_switch);

        // GTK reads the dark preference from its global settings object.
        // Changing the property redraws every window at once.
        auto settings = Gtk::Settings::get_default();
        m_switch.set_active(settings->property_gtk_application_prefer_dark_theme().get_value());
        m_switch.property_active().signal_changed().connect([this] {
            Gtk::Settings::get_default()->property_gtk_application_prefer_dark_theme().set_value(
                m_switch.get_active());
        });
    }

    // Read or set the switch, for example to restore a saved choice.
    bool is_dark() const { return m_switch.get_active(); }
    void set_dark(bool dark) { m_switch.set_active(dark); }

private:
    Gtk::Image m_icon;
    Gtk::Switch m_switch;
};

} // namespace tutorial
