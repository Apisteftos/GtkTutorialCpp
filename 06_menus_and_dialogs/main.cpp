// ============================================================
// 06 - Menus and dialogs
//
// A text viewer. Menus are built from actions: an action is a named
// function ("win.open") and a menu item or key shortcut points to it.
// Three dialogs are shown: file chooser, message dialog, about dialog.
// ============================================================

#include <gtkmm.h>

#include <algorithm>
#include <format>
#include <fstream>
#include <iterator>
#include <print>
#include <string>

#include "style.hpp"
#include "text_stats.hpp"

class ViewerWindow : public Gtk::ApplicationWindow {
public:
    ViewerWindow()
    {
        tutorial::load_style();

        set_title("Text Viewer");
        set_default_size(560, 420);
        set_titlebar(m_header);

        // === EXAMPLE 1 ===
        // Actions: a name and a function. Actions of a window get the
        // prefix "win." when a menu or a shortcut refers to them.
        add_action("open", sigc::mem_fun(*this, &ViewerWindow::on_open));
        add_action("clear", sigc::mem_fun(*this, &ViewerWindow::on_clear));
        add_action("zoom-in", [this] { set_zoom(m_zoom + 1); });
        add_action("zoom-out", [this] { set_zoom(m_zoom - 1); });
        add_action("about", sigc::mem_fun(*this, &ViewerWindow::on_about));

        // A stateful action has a value, here on or off. It shows
        // as a check mark in the menu.
        m_wrap_action = add_action_bool("wrap", [this] { toggle_wrap(); }, true);

        // === EXAMPLE 2 ===
        // A menu is a Gio::Menu. Items are (label, action name) pairs.
        // Sections are separated by a line.
        auto file_section = Gio::Menu::create();
        file_section->append("Open…", "win.open");
        file_section->append("Clear", "win.clear");

        auto view_section = Gio::Menu::create();
        view_section->append("Zoom in", "win.zoom-in");
        view_section->append("Zoom out", "win.zoom-out");
        view_section->append("Wrap lines", "win.wrap");

        auto help_section = Gio::Menu::create();
        help_section->append("About", "win.about");

        auto menu = Gio::Menu::create();
        menu->append_section(file_section);
        menu->append_section(view_section);
        menu->append_section(help_section);

        // === EXAMPLE 3 ===
        // The menu button shows the menu in a popover. A normal button
        // can also trigger an action with set_action_name.
        m_menu_button.set_icon_name("open-menu-symbolic");
        m_menu_button.set_menu_model(menu);
        m_menu_button.set_tooltip_text("Main menu");
        m_header.pack_end(m_menu_button);

        m_open_button.set_icon_name("document-open-symbolic");
        m_open_button.set_action_name("win.open");
        m_open_button.set_tooltip_text("Open a text file (Ctrl+O)");
        m_header.pack_start(m_open_button);

        // Content: a read-only text view in a scrolled card.
        m_text.set_editable(false);
        m_text.set_cursor_visible(false);
        m_text.set_monospace(true);
        m_text.set_wrap_mode(Gtk::WrapMode::WORD);
        m_text.set_left_margin(12);
        m_text.set_right_margin(12);
        m_text.set_top_margin(12);
        m_text.set_bottom_margin(12);

        m_scroll.set_child(m_text);
        m_scroll.set_vexpand(true);
        m_scroll.add_css_class("list-card");
        m_scroll.set_overflow(Gtk::Overflow::HIDDEN);

        m_status.set_halign(Gtk::Align::START);
        m_status.add_css_class("dim");

        m_root.set_margin(18);
        m_root.append(m_scroll);
        m_root.append(m_status);
        set_child(m_root);

        show_text("Sample text",
                  "This is a small text viewer.\n"
                  "\n"
                  "Press Ctrl+O or use the folder button to open a text file.\n"
                  "The menu in the header bar changes the text size and the line wrapping.\n");
        set_zoom(2);
    }

private:
    // === EXAMPLE 4 ===
    // File dialog. It works asynchronously: open() returns at once and
    // the function runs later, when the user has chosen a file or cancelled.
    void on_open()
    {
        auto filter = Gtk::FileFilter::create();
        filter->set_name("Text files");
        filter->add_mime_type("text/plain");

        auto filters = Gio::ListStore<Gtk::FileFilter>::create();
        filters->append(filter);

        auto dialog = Gtk::FileDialog::create();
        dialog->set_title("Open a text file");
        dialog->set_filters(filters);
        dialog->open(*this, [this, dialog](const Glib::RefPtr<Gio::AsyncResult>& result) {
            try {
                load_file(dialog->open_finish(result)->get_path());
            } catch (const Gtk::DialogError& error) {
                // Closing the dialog is not an error. Anything else is shown.
                if (error.code() != Gtk::DialogError::Code::DISMISSED) {
                    show_error("The file dialog failed.", error.what());
                }
            }
        });
    }

    void load_file(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        const std::string content{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        if (!file && !file.eof()) {
            show_error("The file could not be read.", path);
        } else if (!Glib::ustring(content).validate()) {
            show_error("This is not a UTF-8 text file.", path);
        } else {
            show_text(Glib::path_get_basename(path), content);
        }
    }

    // === EXAMPLE 5 ===
    // Message dialog. choose() shows the buttons and tells which one was
    // pressed. The last button can be the default, and one can cancel.
    void on_clear()
    {
        auto dialog = Gtk::AlertDialog::create("Clear the text?");
        dialog->set_detail("The text in the viewer is removed. Files are not changed.");
        dialog->set_buttons({"Cancel", "Clear"});
        dialog->set_cancel_button(0);
        dialog->set_default_button(0);
        dialog->choose(*this, [this, dialog](const Glib::RefPtr<Gio::AsyncResult>& result) {
            try {
                if (dialog->choose_finish(result) == 1) {
                    show_text("", "");
                }
            } catch (const Gtk::DialogError&) {
                // Closed with Escape: nothing to do.
            }
        });
    }

    void show_error(const std::string& message, const std::string& path)
    {
        auto dialog = Gtk::AlertDialog::create(message);
        dialog->set_detail(path);
        dialog->set_buttons({"OK"});
        dialog->show(*this);
    }

    // === EXAMPLE 6 ===
    // The about dialog is ready-made. It deletes itself when it is closed.
    void on_about()
    {
        auto* dialog = new Gtk::AboutDialog();
        dialog->set_transient_for(*this);
        dialog->set_modal(true);
        dialog->set_program_name("Text Viewer");
        dialog->set_version("1.0");
        dialog->set_comments("A small example for menus and dialogs.");
        dialog->set_authors({"GtkTutorialCpp contributors"});
        dialog->set_license_type(Gtk::License::MIT_X11);
        dialog->set_logo_icon_name("text-x-generic");
        dialog->signal_hide().connect([dialog] { delete dialog; });
        dialog->set_visible(true);
    }

    void toggle_wrap()
    {
        bool wrap = true;
        m_wrap_action->get_state(wrap);
        wrap = !wrap;
        m_wrap_action->change_state(wrap);
        m_text.set_wrap_mode(wrap ? Gtk::WrapMode::WORD : Gtk::WrapMode::NONE);
    }

    // The zoom level is a CSS class (zoom-1 ... zoom-5) from common/style.css.
    void set_zoom(int level)
    {
        level = std::clamp(level, 1, 5);
        m_text.remove_css_class(std::format("zoom-{}", m_zoom));
        m_zoom = level;
        m_text.add_css_class(std::format("zoom-{}", m_zoom));
    }

    void show_text(const std::string& name, const std::string& content)
    {
        m_text.get_buffer()->set_text(content);
        m_status.set_label(std::format("{}: {} lines, {} words", name.empty() ? "No file" : name,
                                       viewer::count_lines(content), viewer::count_words(content)));
        std::println("Showing {} ({} bytes)", name, content.size());
    }

    Gtk::HeaderBar m_header;
    Gtk::MenuButton m_menu_button;
    Gtk::Button m_open_button;
    Gtk::Box m_root{Gtk::Orientation::VERTICAL, 12};
    Gtk::ScrolledWindow m_scroll;
    Gtk::TextView m_text;
    Gtk::Label m_status;
    Glib::RefPtr<Gio::SimpleAction> m_wrap_action;
    int m_zoom = 2;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.viewer");

    // === EXAMPLE 7 ===
    // Keyboard shortcuts are attached to action names, in the application.
    app->signal_startup().connect([app] {
        app->set_accels_for_action("win.open", {"<Primary>o"});
        app->set_accels_for_action("win.zoom-in", {"<Primary>plus", "<Primary>equal"});
        app->set_accels_for_action("win.zoom-out", {"<Primary>minus"});
    });

    return app->make_window_and_run<ViewerWindow>(argc, argv);
}
