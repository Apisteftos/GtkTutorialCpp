// ============================================================
// 11 - Notes app
//
// The final project. It combines the ideas of the examples 01 to 10:
// a window with a header bar (01), buttons (02), a paned layout (03),
// a search entry (04), a list (05), a menu and dialogs (06), dark mode (07),
// a small chart (08), a background export (09), and saved settings with
// an icon, a desktop file and a .deb package (10).
//
// The program is split into files:
//   main.cpp          starts the application (this file)
//   note_window.*     the window
//   note_store.hpp    the notes: add, remove, search, save (no GTK code)
//   settings.hpp      the saved window settings (no GTK code)
// ============================================================

#include <gtkmm.h>

#include "note_window.hpp"

// === EXAMPLE 1 ===
// Keyboard shortcuts are connected to the window actions.
// They are set when the application starts, before the window exists.
int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.notes");

    app->signal_startup().connect([app] {
        app->set_accels_for_action("win.new", {"<Primary>n"});
        app->set_accels_for_action("win.delete", {"<Primary>d"});
        app->set_accels_for_action("win.export", {"<Primary>e"});
        app->set_accels_for_action("win.search", {"<Primary>f"});
    });

    // === EXAMPLE 2 ===
    // Create the window and run until it is closed.
    return app->make_window_and_run<NotesWindow>(argc, argv);
}
