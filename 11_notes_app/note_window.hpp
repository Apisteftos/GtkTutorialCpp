// The main window of the notes application.
// The implementation is in note_window.cpp.
#pragma once

#include <gtkmm.h>

#include <atomic>
#include <filesystem>
#include <string>
#include <thread>

#include "note_store.hpp"
#include "settings.hpp"
#include "theme_picker.hpp"
#include "theme_switch.hpp"

// One row of the list. The list model needs objects, so every note
// is shown through a small NoteItem (see example 05).
class NoteItem : public Glib::Object {
public:
    static Glib::RefPtr<NoteItem> create(int id, std::string title, std::string date)
    {
        return Glib::make_refptr_for_instance(new NoteItem(id, std::move(title), std::move(date)));
    }

    int id() const { return m_id; }
    const std::string& title() const { return m_title; }
    const std::string& date() const { return m_date; }

protected:
    NoteItem(int id, std::string title, std::string date)
    : Glib::ObjectBase(typeid(NoteItem)), Glib::Object(), m_id(id), m_title(std::move(title)),
      m_date(std::move(date))
    {
    }

private:
    int m_id;
    std::string m_title;
    std::string m_date;
};

class NotesWindow : public Gtk::ApplicationWindow {
public:
    NotesWindow();
    ~NotesWindow() override;

private:
    // building the window
    void build_header();
    void build_sidebar();
    void build_editor();
    void build_actions();

    // notes
    void refresh(int select_id);
    void sync_editor();
    void show_note(int id);
    void on_text_changed();
    void on_new();
    void on_delete();
    void save_notes();
    void save_settings();

    // export (runs in another thread)
    void on_export();
    void start_export(const std::string& path);
    void export_notes(std::stop_token stop, std::vector<notes::Note> snapshot, std::string path);
    void on_export_progress();

    // dialogs and drawing
    void on_about();
    void show_error(const std::string& message, const std::string& detail);
    void draw_bars(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);

    // data
    std::filesystem::path m_notes_path;
    std::filesystem::path m_settings_path;
    notes::NoteStore m_store;
    app::Settings m_settings;
    int m_current_id = -1;
    bool m_refreshing = false;
    bool m_loading = false;

    // widgets
    Gtk::HeaderBar m_header;
    Gtk::Button m_new_button;
    Gtk::Button m_delete_button;
    Gtk::MenuButton m_menu_button;
    tutorial::ThemeSwitch m_theme_switch;
    tutorial::ThemePicker m_theme_picker;

    Gtk::Box m_root{Gtk::Orientation::VERTICAL};
    Gtk::Paned m_paned{Gtk::Orientation::HORIZONTAL};
    Gtk::Box m_sidebar{Gtk::Orientation::VERTICAL, 12};
    Gtk::SearchEntry m_search;
    Gtk::ScrolledWindow m_list_scroll;
    Gtk::ListView m_list;
    Glib::RefPtr<Gio::ListStore<NoteItem>> m_items;
    Glib::RefPtr<Gtk::SingleSelection> m_selection;
    Gtk::Label m_bars_title;
    Gtk::DrawingArea m_bars;

    Gtk::ScrolledWindow m_editor_scroll;
    Gtk::TextView m_text;

    Gtk::Box m_status_bar{Gtk::Orientation::HORIZONTAL, 12};
    Gtk::Label m_status;
    Gtk::ProgressBar m_export_progress;

    Glib::RefPtr<Gio::SimpleAction> m_delete_action;
    Glib::RefPtr<Gio::SimpleAction> m_export_action;
    sigc::connection m_save_timer;

    // export state, shared with the worker thread
    Glib::Dispatcher m_dispatcher;
    std::atomic<int> m_export_done{0};
    std::atomic<bool> m_export_running{false};
    int m_export_total = 0;

    // The thread is the last member: it is stopped and joined first (see example 09).
    std::jthread m_worker;
};
