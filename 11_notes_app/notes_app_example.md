# 11 - Notes app

## Goal

The final project. A small notes application that combines everything from
the examples 01 to 10: header bar and buttons, a paned layout, a search field, a list,
a menu with shortcuts and dialogs, dark mode, a small chart, a background export, and saved
settings with an icon, a desktop file and a `.deb` package.

## Screenshot

Light mode:

![Notes in light mode](screenshot.png)

Dark mode:

![Notes in dark mode](screenshot_dark.png)

## Build and run

From the repository root:

```bash
cmake -S 11_notes_app -B build/11_notes_app
cmake --build build/11_notes_app
./build/11_notes_app/notes
ctest --test-dir build/11_notes_app
```

Build the package (it is only inspected, not installed):

```bash
cd build/11_notes_app
cpack -G DEB
dpkg-deb -I gtktutorial-notes_1.0.0_amd64.deb
dpkg-deb -c gtktutorial-notes_1.0.0_amd64.deb
```

Keys: Ctrl+N new note, Ctrl+D delete, Ctrl+F search, Ctrl+E export.

## Code

### `main.cpp`

```cpp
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
```

### `note_window.cpp`

```cpp
// The notes window. The parts are marked with the number of the example
// that explains them.

#include "note_window.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <print>

#include "style.hpp"
#include "widgets.hpp"

namespace {

std::int64_t now()
{
    return Glib::DateTime::create_now_utc().to_unix();
}

std::string format_date(std::int64_t seconds)
{
    return Glib::DateTime::create_now_local(seconds).format("%Y-%m-%d %H:%M");
}

} // namespace

NotesWindow::NotesWindow()
{
    tutorial::load_style();

    // === EXAMPLE 10: settings ===
    // Notes go to the user data folder, settings to the config folder.
    m_notes_path = std::filesystem::path(Glib::get_user_data_dir()) / "gtktutorial-notes" / "notes.dat";
    m_settings_path = std::filesystem::path(Glib::get_user_config_dir()) / "gtktutorial-notes" / "settings.conf";
    m_settings = app::load(m_settings_path);
    m_store = notes::NoteStore::load(m_notes_path);
    if (m_store.all().empty()) {
        m_store.add("Welcome to Notes\n\nPick a note on the left, or press Ctrl+N for a new one.\n"
                    "Notes are saved while you type.",
                    now());
        m_store.add("Shopping list\n\n- apples\n- bread\n- tea", now() - 3600);
    }

    set_title("Notes");
    set_default_size(m_settings.width, m_settings.height);
    set_titlebar(m_header);

    build_header();
    build_sidebar();
    build_editor();
    build_actions();

    // === EXAMPLE 3: layouts ===
    // A Paned has two children and a handle between them that the user drags.
    m_paned.set_start_child(m_sidebar);
    m_paned.set_end_child(m_editor_scroll);
    m_paned.set_position(m_settings.sidebar_width);
    m_paned.set_resize_start_child(false);
    m_paned.set_shrink_start_child(false);
    m_paned.set_shrink_end_child(false);
    m_paned.set_vexpand(true);

    m_export_progress.set_visible(false);
    m_export_progress.set_valign(Gtk::Align::CENTER);
    m_export_progress.set_size_request(160, -1);
    m_status.set_hexpand(true);
    m_status.set_halign(Gtk::Align::START);
    m_status.add_css_class("dim");
    m_status_bar.set_margin(12);
    m_status_bar.append(m_status);
    m_status_bar.append(m_export_progress);

    m_root.append(m_paned);
    m_root.append(m_status_bar);
    set_child(m_root);

    // === EXAMPLE 9: threads ===
    // Created here in the main thread; the handler runs in the main thread.
    m_dispatcher.connect(sigc::mem_fun(*this, &NotesWindow::on_export_progress));

    // === EXAMPLE 10: settings ===
    // Save everything when the window closes.
    signal_close_request().connect(
        [this] {
            m_save_timer.disconnect();
            save_notes();
            save_settings();
            return false;
        },
        false);

    int newest = -1;
    if (const auto found = m_store.search(""); !found.empty()) {
        newest = found.front()->id;
    }
    refresh(newest);
}

NotesWindow::~NotesWindow()
{
    m_save_timer.disconnect();
}

void NotesWindow::build_header()
{
    // === EXAMPLE 2: buttons ===
    // Icon buttons with tooltips. They trigger actions (see example 06).
    m_new_button.set_icon_name("document-new-symbolic");
    m_new_button.set_action_name("win.new");
    m_new_button.set_tooltip_text("New note (Ctrl+N)");
    m_header.pack_start(m_new_button);

    m_delete_button.set_icon_name("user-trash-symbolic");
    m_delete_button.set_action_name("win.delete");
    m_delete_button.set_tooltip_text("Delete note (Ctrl+D)");
    m_header.pack_start(m_delete_button);

    // === EXAMPLE 6: menus ===
    auto file_section = Gio::Menu::create();
    file_section->append("New note", "win.new");
    file_section->append("Delete note", "win.delete");
    file_section->append("Export all notes…", "win.export");

    auto find_section = Gio::Menu::create();
    find_section->append("Find", "win.search");

    auto help_section = Gio::Menu::create();
    help_section->append("About", "win.about");

    auto menu = Gio::Menu::create();
    menu->append_section(file_section);
    menu->append_section(find_section);
    menu->append_section(help_section);

    m_menu_button.set_icon_name("open-menu-symbolic");
    m_menu_button.set_menu_model(menu);
    m_menu_button.set_tooltip_text("Main menu");
    m_header.pack_end(m_menu_button);

    // === EXAMPLE 7: themes ===
    m_header.pack_end(m_theme_switch);
    m_header.pack_end(m_theme_picker);
    m_theme_switch.set_dark(m_settings.dark);
    m_theme_picker.select_theme(m_settings.theme);
    tutorial::signal_theme_changed().connect(sigc::mem_fun(m_bars, &Gtk::DrawingArea::queue_draw));
}

void NotesWindow::build_sidebar()
{
    // === EXAMPLE 4: input widgets ===
    // The search entry filters the list while the user types.
    m_search.set_placeholder_text("Search notes");
    m_search.signal_search_changed().connect([this] { refresh(m_current_id); });

    // === EXAMPLE 5: lists ===
    // The model is a ListStore of NoteItem. The factory builds one row
    // (two labels) for every visible item.
    m_items = Gio::ListStore<NoteItem>::create();
    m_selection = Gtk::SingleSelection::create(m_items);

    auto factory = Gtk::SignalListItemFactory::create();
    factory->signal_setup().connect([](const Glib::RefPtr<Gtk::ListItem>& item) {
        auto* row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 2);
        row->add_css_class("note-row");
        auto* title = Gtk::make_managed<Gtk::Label>();
        title->set_halign(Gtk::Align::START);
        title->set_ellipsize(Pango::EllipsizeMode::END);
        title->add_css_class("card-title");
        auto* date = Gtk::make_managed<Gtk::Label>();
        date->set_halign(Gtk::Align::START);
        date->add_css_class("dim");
        row->append(*title);
        row->append(*date);
        item->set_child(*row);
    });
    factory->signal_bind().connect([](const Glib::RefPtr<Gtk::ListItem>& item) {
        auto note = std::dynamic_pointer_cast<NoteItem>(item->get_item());
        auto* row = dynamic_cast<Gtk::Box*>(item->get_child());
        auto* title = dynamic_cast<Gtk::Label*>(row->get_first_child());
        auto* date = dynamic_cast<Gtk::Label*>(title->get_next_sibling());
        title->set_text(note->title());
        date->set_text(note->date());
    });

    m_list.set_model(m_selection);
    m_list.set_factory(factory);
    m_selection->property_selected().signal_changed().connect([this] {
        if (!m_refreshing) {
            sync_editor();
        }
    });

    m_list_scroll.set_child(m_list);
    m_list_scroll.set_vexpand(true);
    m_list_scroll.add_css_class("list-card");
    m_list_scroll.set_overflow(Gtk::Overflow::HIDDEN);

    // === EXAMPLE 8: drawing ===
    // A tiny bar chart: one bar per note, as high as the note is long.
    m_bars_title.set_label("Note sizes");
    m_bars_title.set_halign(Gtk::Align::START);
    m_bars_title.add_css_class("dim");
    m_bars.set_content_height(48);
    m_bars.set_draw_func(sigc::mem_fun(*this, &NotesWindow::draw_bars));

    m_sidebar.set_margin(12);
    m_sidebar.set_size_request(200, -1);
    m_sidebar.append(m_search);
    m_sidebar.append(m_list_scroll);
    m_sidebar.append(m_bars_title);
    m_sidebar.append(m_bars);
}

void NotesWindow::build_editor()
{
    m_text.set_wrap_mode(Gtk::WrapMode::WORD);
    m_text.set_left_margin(12);
    m_text.set_right_margin(12);
    m_text.set_top_margin(12);
    m_text.set_bottom_margin(12);
    m_text.get_buffer()->signal_changed().connect(sigc::mem_fun(*this, &NotesWindow::on_text_changed));

    m_editor_scroll.set_child(m_text);
    m_editor_scroll.set_margin(12);
    m_editor_scroll.set_margin_start(0);
    m_editor_scroll.add_css_class("list-card");
    m_editor_scroll.set_overflow(Gtk::Overflow::HIDDEN);
}

void NotesWindow::build_actions()
{
    // === EXAMPLE 6: menus and dialogs ===
    add_action("new", sigc::mem_fun(*this, &NotesWindow::on_new));
    m_delete_action = add_action("delete", sigc::mem_fun(*this, &NotesWindow::on_delete));
    m_export_action = add_action("export", sigc::mem_fun(*this, &NotesWindow::on_export));
    add_action("search", [this] { m_search.grab_focus(); });
    add_action("about", sigc::mem_fun(*this, &NotesWindow::on_about));
}

// Fills the list from the store. The note with select_id stays selected
// if it is still in the list, otherwise the first one is selected.
void NotesWindow::refresh(int select_id)
{
    m_refreshing = true;
    m_items->remove_all();
    guint select_index = GTK_INVALID_LIST_POSITION;
    guint index = 0;
    const std::string query = m_search.get_text();
    for (const notes::Note* note : m_store.search(query)) {
        m_items->append(NoteItem::create(note->id, notes::title_of(*note), format_date(note->modified)));
        if (note->id == select_id) {
            select_index = index;
        }
        ++index;
    }
    m_refreshing = false;

    if (select_index == GTK_INVALID_LIST_POSITION && index > 0) {
        select_index = 0;
    }
    if (select_index != GTK_INVALID_LIST_POSITION) {
        m_selection->set_selected(select_index);
    }
    sync_editor();

    m_status.set_label(std::format("{} of {} notes", m_items->get_n_items(), m_store.all().size()));
    m_bars.queue_draw();
}

// Shows the selected note in the editor.
void NotesWindow::sync_editor()
{
    auto item = std::dynamic_pointer_cast<NoteItem>(m_selection->get_selected_item());
    show_note(item ? item->id() : -1);
}

void NotesWindow::show_note(int id)
{
    if (id == m_current_id) {
        return; // already shown, keep the cursor where it is
    }
    m_loading = true;
    const notes::Note* note = m_store.find(id);
    m_text.get_buffer()->set_text(note ? note->text : "");
    m_text.set_sensitive(note != nullptr);
    m_loading = false;

    m_current_id = note ? id : -1;
    m_delete_action->set_enabled(note != nullptr);
}

void NotesWindow::on_text_changed()
{
    if (m_loading || m_current_id < 0) {
        return;
    }
    m_store.update(m_current_id, m_text.get_buffer()->get_text(), now());

    // Save a moment after the last key press, not after every key.
    m_save_timer.disconnect();
    m_save_timer = Glib::signal_timeout().connect(
        [this] {
            save_notes();
            refresh(m_current_id);
            return false;
        },
        800);
}

void NotesWindow::on_new()
{
    m_search.set_text(""); // a new, empty note must not be hidden by a search
    const int id = m_store.add("", now());
    save_notes();
    refresh(id);
    m_text.grab_focus();
}

void NotesWindow::on_delete()
{
    const notes::Note* note = m_store.find(m_current_id);
    if (note == nullptr) {
        return;
    }
    auto dialog = Gtk::AlertDialog::create("Delete this note?");
    dialog->set_detail(notes::title_of(*note));
    dialog->set_buttons({"Cancel", "Delete"});
    dialog->set_cancel_button(0);
    dialog->set_default_button(0);
    dialog->choose(*this, [this, dialog](const Glib::RefPtr<Gio::AsyncResult>& result) {
        try {
            if (dialog->choose_finish(result) == 1) {
                m_save_timer.disconnect();
                m_store.remove(m_current_id);
                m_current_id = -1;
                save_notes();
                refresh(-1);
            }
        } catch (const Gtk::DialogError&) {
            // Closed with Escape: nothing to do.
        }
    });
}

void NotesWindow::save_notes()
{
    if (!m_store.save(m_notes_path)) {
        std::println(stderr, "The notes could not be saved.");
    }
}

void NotesWindow::save_settings()
{
    app::Settings settings;
    settings.dark = m_theme_switch.is_dark();
    settings.theme = m_theme_picker.theme_id();
    get_default_size(settings.width, settings.height);
    settings.sidebar_width = m_paned.get_position();
    if (!app::save(settings, m_settings_path)) {
        std::println(stderr, "The settings could not be saved.");
    }
}

// === EXAMPLE 9: threads ===
// Exporting runs in a jthread. The thread gets a copy of the notes, so it
// never touches the store or any widget. It reports progress with an atomic
// number and the dispatcher.
void NotesWindow::on_export()
{
    auto dialog = Gtk::FileDialog::create();
    dialog->set_title("Export all notes");
    dialog->set_initial_name("notes.txt");
    dialog->save(*this, [this, dialog](const Glib::RefPtr<Gio::AsyncResult>& result) {
        try {
            start_export(dialog->save_finish(result)->get_path());
        } catch (const Gtk::DialogError& error) {
            if (error.code() != Gtk::DialogError::Code::DISMISSED) {
                show_error("The file dialog failed.", error.what());
            }
        }
    });
}

void NotesWindow::start_export(const std::string& path)
{
    m_export_total = static_cast<int>(m_store.all().size());
    m_export_done = 0;
    m_export_running = true;
    m_export_action->set_enabled(false);
    m_export_progress.set_fraction(0.0);
    m_export_progress.set_visible(true);
    m_status.set_label("Exporting...");

    m_worker = std::jthread([this, snapshot = m_store.all(), path](std::stop_token stop) {
        export_notes(stop, snapshot, path);
    });
}

void NotesWindow::export_notes(std::stop_token stop, std::vector<notes::Note> snapshot, std::string path)
{
    std::ofstream file(path, std::ios::trunc);
    int done = 0;
    for (const notes::Note& note : snapshot) {
        if (stop.stop_requested()) {
            break;
        }
        file << "=== " << notes::title_of(note) << " ===\n" << note.text << "\n\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(150)); // makes the progress visible
        m_export_done = ++done;
        m_dispatcher.emit();
    }
    m_export_running = false;
    m_dispatcher.emit();
}

void NotesWindow::on_export_progress()
{
    if (m_export_total > 0) {
        m_export_progress.set_fraction(static_cast<double>(m_export_done) / m_export_total);
    }
    if (m_export_running || !m_export_progress.get_visible()) {
        return;
    }
    m_export_progress.set_visible(false);
    m_export_action->set_enabled(true);
    m_status.set_label(std::format("Exported {} notes.", m_export_done.load()));
}

void NotesWindow::on_about()
{
    auto* dialog = new Gtk::AboutDialog();
    dialog->set_transient_for(*this);
    dialog->set_modal(true);
    dialog->set_program_name("Notes");
    dialog->set_version("1.0");
    dialog->set_comments("A small notes application that combines the examples of this tutorial.");
    dialog->set_authors({"GtkTutorialCpp contributors"});
    dialog->set_license_type(Gtk::License::MIT_X11);
    dialog->set_logo_icon_name("org.example.gtktutorial.notes");
    dialog->signal_hide().connect([dialog] { delete dialog; });
    dialog->set_visible(true);
}

void NotesWindow::show_error(const std::string& message, const std::string& detail)
{
    auto dialog = Gtk::AlertDialog::create(message);
    dialog->set_detail(detail);
    dialog->set_buttons({"OK"});
    dialog->show(*this);
}

void NotesWindow::draw_bars(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
    constexpr std::size_t max_bars = 24;
    const auto& all = m_store.all();
    if (all.empty()) {
        return;
    }
    const std::size_t first = all.size() > max_bars ? all.size() - max_bars : 0;
    std::size_t longest = 1;
    for (std::size_t i = first; i < all.size(); ++i) {
        longest = std::max(longest, all[i].text.size());
    }

    const double slot = static_cast<double>(width) / max_bars;
    const Gdk::RGBA accent = tutorial::accent_color();
    cr->set_source_rgb(accent.get_red(), accent.get_green(), accent.get_blue());
    for (std::size_t i = first; i < all.size(); ++i) {
        const double bar_height = std::max(3.0, height * static_cast<double>(all[i].text.size()) / longest);
        const double x = slot * static_cast<double>(i - first);
        cr->rectangle(x + 1.5, height - bar_height, slot - 3.0, bar_height);
    }
    cr->fill();
}
```

### `notes_test.cpp`

```cpp
// Tests for note_store.hpp and settings.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <filesystem>
#include <locale>
#include <print>
#include <string>

#include "note_store.hpp"
#include "settings.hpp"

static int failures = 0;

// glibmm sets the C++ locale of a GTK program to the locale of the user.
// In some languages numbers then get a thousands separator (1.000 or 1 000).
// This facet does the same, so the tests find code that depends on the locale.
struct GroupedNumbers : std::numpunct<char> {
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
};

static void expect(const std::string& what, bool ok)
{
    if (!ok) {
        std::println("FAIL {}", what);
        ++failures;
    }
}

int main()
{
    std::locale::global(std::locale(std::locale::classic(), new GroupedNumbers));

    // --- titles ---
    expect("title is the first line", notes::title_of({1, 0, "Shopping\nmilk"}) == "Shopping");
    expect("title skips empty lines", notes::title_of({1, 0, "\n  \n  Plan\nmore"}) == "Plan");
    expect("empty note has a name", notes::title_of({1, 0, ""}) == "Untitled note");
    expect("long title is cut", notes::title_of({1, 0, std::string(100, 'a')}) == std::string(40, 'a') + "...");
    // 20 times a two byte character: the cut must not split one.
    std::string two_byte;
    for (int i = 0; i < 30; ++i) {
        two_byte += "\xC3\xA4";
    }
    const std::string cut_title = notes::title_of({1, 0, two_byte});
    expect("title is cut between characters", cut_title == two_byte.substr(0, 40) + "...");

    // --- add, update, remove ---
    notes::NoteStore store;
    const int first = store.add("Apples", 100);
    const int second = store.add("Bananas and apples", 200);
    const int third = store.add("Cherries", 150);
    expect("ids are different", first != second && second != third);
    expect("three notes", store.all().size() == 3);

    expect("update works", store.update(first, "Apricots", 300));
    expect("update changes the time", store.find(first)->modified == 300);
    expect("update of unknown id fails", !store.update(999, "x", 1));

    // --- search ---
    expect("empty query finds all", store.search("").size() == 3);
    expect("newest first", store.search("")[0]->id == first && store.search("")[2]->id == third);
    expect("search ignores case", store.search("BANANA").size() == 1);
    expect("search finds two", store.search("ap").size() == 2);
    expect("search finds nothing", store.search("xyz").empty());

    expect("remove works", store.remove(second));
    expect("remove of unknown id fails", !store.remove(second));
    expect("two notes left", store.all().size() == 2);

    // --- escaping and the file format ---
    const std::string tricky = "line one\nline\ttwo\\ with backslash\r\nend";
    expect("escape round trip", notes::unescape(notes::escape(tricky)) == tricky);
    expect("escaped text has no line break", notes::escape("a\nb").find('\n') == std::string::npos);

    notes::NoteStore tricky_store;
    tricky_store.add(tricky, 1798026151);
    const notes::NoteStore copy = notes::NoteStore::parse(tricky_store.serialize());
    expect("serialize and parse", copy.all().size() == 1 && copy.all()[0].text == tricky && copy.all()[0].modified == 1798026151);

    const notes::NoteStore broken = notes::NoteStore::parse("nonsense\n1\t2\n x\t5\thello\n7\t9\tgood\n");
    expect("broken lines are skipped", broken.all().size() == 1 && broken.all()[0].id == 7);

    notes::NoteStore continued = notes::NoteStore::parse("7\t9\tgood\n");
    expect("new ids continue after loaded ids", continued.add("new", 1) == 8);

    // --- files ---
    const auto folder = std::filesystem::temp_directory_path() / "gtktutorial_notes_test";
    std::filesystem::remove_all(folder);
    const auto path = folder / "data" / "notes.dat";
    expect("save creates folders", store.save(path));
    expect("load gives the same notes", notes::NoteStore::load(path).all().size() == 2);
    expect("missing file gives an empty store", notes::NoteStore::load(folder / "none.dat").all().empty());

    // --- settings ---
    app::Settings settings;
    settings.dark = true;
    settings.theme = "dracula";
    settings.width = 1000;
    settings.sidebar_width = 333;
    expect("settings save", app::save(settings, folder / "cfg" / "settings.conf"));
    const app::Settings loaded = app::load(folder / "cfg" / "settings.conf");
    expect("settings round trip", loaded.dark && loaded.width == 1000 && loaded.sidebar_width == 333);
    expect("theme is saved", loaded.theme == "dracula");
    expect("default theme is blue", app::Settings{}.theme == "blue");
    expect("missing settings give defaults", !app::load(folder / "x.conf").dark);
    expect("settings are clamped", app::from_text("width=5\nsidebar_width=99999\n").width == 400);
    expect("sidebar is clamped", app::from_text("sidebar_width=99999\n").sidebar_width == 800);
    expect("bad number keeps default", app::from_text("height=abc\n").height == app::Settings{}.height);
    std::filesystem::remove_all(folder);

    if (failures == 0) {
        std::println("notes_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
```

### `note_store.hpp`

```cpp
// The notes and everything that can be done with them, without GTK.
// Adding, removing, searching, saving and loading are tested in notes_test.cpp.
//
// File format: one note per line, "id<TAB>modified<TAB>text". In the text,
// a backslash, a line break, a tab and a carriage return are written as
// \\ , \n , \t and \r, so every note stays on one line.
#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace notes {

struct Note {
    int id = 0;
    std::int64_t modified = 0; // seconds since 1970
    std::string text;
};

// The title is the first line that is not empty, cut to 40 bytes
// (never in the middle of a UTF-8 character).
inline std::string title_of(const Note& note)
{
    constexpr std::size_t max_length = 40;
    std::istringstream in(note.text);
    std::string line;
    while (std::getline(in, line)) {
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos) {
            continue;
        }
        line = line.substr(first);
        if (line.size() > max_length) {
            std::size_t cut = max_length;
            while (cut > 0 && (static_cast<unsigned char>(line[cut]) & 0xC0) == 0x80) {
                --cut;
            }
            line = line.substr(0, cut) + "...";
        }
        return line;
    }
    return "Untitled note";
}

inline std::string escape(std::string_view text)
{
    std::string out;
    for (char c : text) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\t': out += "\\t"; break;
        case '\r': out += "\\r"; break;
        default: out += c; break;
        }
    }
    return out;
}

inline std::string unescape(std::string_view text)
{
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            ++i;
            switch (text[i]) {
            case 'n': out += '\n'; break;
            case 't': out += '\t'; break;
            case 'r': out += '\r'; break;
            default: out += text[i]; break;
            }
        } else {
            out += text[i];
        }
    }
    return out;
}

class NoteStore {
public:
    const std::vector<Note>& all() const { return m_notes; }

    // Adds a note and returns its id.
    int add(std::string text, std::int64_t now)
    {
        m_notes.push_back(Note{m_next_id, now, std::move(text)});
        return m_next_id++;
    }

    bool remove(int id)
    {
        const auto removed = std::erase_if(m_notes, [id](const Note& n) { return n.id == id; });
        return removed > 0;
    }

    // Replaces the text of a note. Returns false if the id does not exist.
    bool update(int id, std::string text, std::int64_t now)
    {
        Note* note = find_mutable(id);
        if (note == nullptr) {
            return false;
        }
        note->text = std::move(text);
        note->modified = now;
        return true;
    }

    const Note* find(int id) const
    {
        const auto it = std::ranges::find(m_notes, id, &Note::id);
        return it == m_notes.end() ? nullptr : &*it;
    }

    // Notes that contain the query (letters are compared without case),
    // the most recently changed first. An empty query finds all notes.
    std::vector<const Note*> search(std::string_view query) const
    {
        std::vector<const Note*> found;
        for (const Note& note : m_notes) {
            if (query.empty() || contains_ignore_case(note.text, query)) {
                found.push_back(&note);
            }
        }
        std::ranges::stable_sort(found, [](const Note* a, const Note* b) {
            return a->modified > b->modified;
        });
        return found;
    }

    std::string serialize() const
    {
        // std::format does not use the locale of the program, so a number
        // never gets a thousands separator that could not be read back.
        std::string out;
        for (const Note& note : m_notes) {
            out += std::format("{}\t{}\t{}\n", note.id, note.modified, escape(note.text));
        }
        return out;
    }

    // Broken lines are skipped.
    static NoteStore parse(std::string_view text)
    {
        NoteStore store;
        std::istringstream in{std::string(text)};
        std::string line;
        while (std::getline(in, line)) {
            const auto first_tab = line.find('\t');
            const auto second_tab = first_tab == std::string::npos ? first_tab : line.find('\t', first_tab + 1);
            if (second_tab == std::string::npos) {
                continue;
            }
            Note note;
            if (!to_number(std::string_view(line).substr(0, first_tab), note.id) ||
                !to_number(std::string_view(line).substr(first_tab + 1, second_tab - first_tab - 1), note.modified)) {
                continue;
            }
            note.text = unescape(std::string_view(line).substr(second_tab + 1));
            store.m_next_id = std::max(store.m_next_id, note.id + 1);
            store.m_notes.push_back(std::move(note));
        }
        return store;
    }

    bool save(const std::filesystem::path& path) const
    {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return false;
        }
        std::ofstream file(path, std::ios::trunc);
        file << serialize();
        return static_cast<bool>(file);
    }

    // A missing file gives an empty store.
    static NoteStore load(const std::filesystem::path& path)
    {
        std::ifstream file(path);
        if (!file) {
            return NoteStore{};
        }
        std::ostringstream content;
        content << file.rdbuf();
        return parse(content.str());
    }

private:
    Note* find_mutable(int id)
    {
        const auto it = std::ranges::find(m_notes, id, &Note::id);
        return it == m_notes.end() ? nullptr : &*it;
    }

    static bool contains_ignore_case(std::string_view text, std::string_view query)
    {
        const auto it = std::ranges::search(text, query, [](unsigned char a, unsigned char b) {
            return std::tolower(a) == std::tolower(b);
        });
        return !it.empty();
    }

    template <typename T>
    static bool to_number(std::string_view text, T& value)
    {
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        return result.ec == std::errc() && result.ptr == text.data() + text.size();
    }

    std::vector<Note> m_notes;
    int m_next_id = 1;
};

} // namespace notes
```

### `note_window.hpp`

```cpp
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
```

### `settings.hpp`

```cpp
// The saved window settings (see example 10 for the explanation).
// One "key=value" per line. Missing or broken values give the defaults.
#pragma once

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace app {

struct Settings {
    bool dark = false;
    std::string theme = "blue"; // id of the colour theme, see common/themes.hpp
    int width = 900;
    int height = 600;
    int sidebar_width = 280;
};

inline std::string to_text(const Settings& settings)
{
    // std::format ignores the locale of the program: no thousands separators.
    return std::format("dark={}\ntheme={}\nwidth={}\nheight={}\nsidebar_width={}\n", settings.dark ? 1 : 0,
                       settings.theme, settings.width, settings.height, settings.sidebar_width);
}

inline Settings from_text(std::string_view text)
{
    auto number = [](std::string_view value, int fallback) {
        int result = fallback;
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        return (parsed.ec == std::errc() && parsed.ptr == value.data() + value.size()) ? result : fallback;
    };

    Settings settings;
    std::istringstream in{std::string(text)};
    std::string line;
    while (std::getline(in, line)) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        if (key == "dark") {
            settings.dark = value == "1";
        } else if (key == "theme") {
            settings.theme = value;
        } else if (key == "width") {
            settings.width = number(value, settings.width);
        } else if (key == "height") {
            settings.height = number(value, settings.height);
        } else if (key == "sidebar_width") {
            settings.sidebar_width = number(value, settings.sidebar_width);
        }
    }
    settings.width = std::clamp(settings.width, 400, 4000);
    settings.height = std::clamp(settings.height, 300, 4000);
    settings.sidebar_width = std::clamp(settings.sidebar_width, 160, 800);
    return settings;
}

inline bool save(const Settings& settings, const std::filesystem::path& path)
{
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) {
        return false;
    }
    std::ofstream file(path, std::ios::trunc);
    file << to_text(settings);
    return static_cast<bool>(file);
}

inline Settings load(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) {
        return Settings{};
    }
    std::ostringstream content;
    content << file.rdbuf();
    return from_text(content.str());
}

} // namespace app
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(notes_app VERSION 1.0.0 LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)
include(GNUInstallDirs)

enable_testing()

add_tutorial_example(notes_app
    main.cpp
    note_window.cpp
    note_window.hpp
    note_store.hpp
    settings.hpp)
set_target_properties(notes_app PROPERTIES OUTPUT_NAME notes)

# Storing, searching and saving notes do not need a window, so they have a test.
add_tutorial_test(notes_test notes_test.cpp)

# === Installing ===
set(app_id org.example.gtktutorial.notes)
install(TARGETS notes_app RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${app_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES ${app_id}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# === Packaging ===
# Only when this folder is built on its own: "cpack -G DEB" in the build folder.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME gtktutorial-notes)
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Small GTK 4 notes application")
    set(CPACK_PACKAGE_CONTACT "GtkTutorialCpp contributors <noreply@example.org>")
    set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
    set(CPACK_DEBIAN_PACKAGE_SECTION utils)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    include(CPack)
endif()
```

The files that CMake installs:

### `org.example.gtktutorial.notes.desktop`

```ini
[Desktop Entry]
Type=Application
Name=Notes
Comment=Small notes application
Exec=notes
Icon=org.example.gtktutorial.notes
Terminal=false
Categories=Utility;TextEditor;GTK;
StartupNotify=true
```

### `org.example.gtktutorial.notes.svg`

```xml
<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
  <defs>
    <linearGradient id="background" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#3b82f6"/>
      <stop offset="1" stop-color="#1d4ed8"/>
    </linearGradient>
  </defs>
  <rect x="8" y="8" width="112" height="112" rx="26" fill="url(#background)"/>
  <path d="M36 28h40l20 20v52a8 8 0 0 1-8 8H36a8 8 0 0 1-8-8V36a8 8 0 0 1 8-8z" fill="#ffffff"/>
  <path d="M76 28v14a6 6 0 0 0 6 6h14z" fill="#bfdbfe"/>
  <rect x="42" y="62" width="44" height="6" rx="3" fill="#2563eb"/>
  <rect x="42" y="76" width="44" height="6" rx="3" fill="#93c5fd"/>
  <rect x="42" y="90" width="28" height="6" rx="3" fill="#93c5fd"/>
</svg>
```

## Explanation

**Files.** A bigger program is split by task. `main.cpp` only starts the application.
`note_window.hpp` and `note_window.cpp` contain the window. `note_store.hpp` and
`settings.hpp` are the data and the files, with no GTK code at all, so
`notes_test.cpp` can test them with CTest. The `.cpp` file marks each part with the number
of the example that explains it.

**Where each idea comes from.**

| Example | Used here |
| --- | --- |
| 01, 02 | `HeaderBar`, icon buttons with tooltips |
| 03 | `Paned` with a draggable handle |
| 04 | `SearchEntry` filters the list while typing |
| 05 | `ListView` with a `ListStore` and a row factory |
| 06 | `Gio::Menu`, actions, shortcuts, `AlertDialog`, `FileDialog`, `AboutDialog` |
| 07 | `ThemeSwitch`, `ThemePicker` with 14 colour themes, and the shared style sheet |
| 08 | `DrawingArea`: one bar per note |
| 09 | `std::jthread`, `Glib::Dispatcher` and `std::atomic` for the export |
| 10 | settings file, install rules, `.desktop` file, icon, CPack |

**Data flow.** The `NoteStore` is the single source of truth. The list is rebuilt from it
by `refresh()`, which keeps the selected note selected by remembering its id. The editor shows
the selected note. When the text changes, the store is updated at once and a timer saves the
file 800 ms after the last key press, so the program does not write to the disk on every key.
The file is also written when the window closes.

**Guards.** Setting the text of the editor or refilling the list triggers the same signals
that a user action would. Two flags, `m_loading` and `m_refreshing`, tell the handlers to ignore
changes the program makes itself.

**File format.** One note per line: `id`, time and the text with line breaks written as `\n`.
Broken lines are skipped when loading, so a damaged file never stops the program. Numbers
are written with `std::format` because glibmm sets the locale of the program, and a stream
could add thousands separators that cannot be read back (see example 10). The test checks this
with such a locale.

**Export.** The export copies the notes first and gives the copy to the thread, so the thread
never touches the store or a widget. It reports progress through an atomic number and the
dispatcher. The thread is the last member of the window, so closing the window stops
and joins it safely (see example 09).

**Themes.** The header bar has the theme list and the dark mode switch from example 07.
Both choices are part of `app::Settings` (`theme` is the id of the theme, for example
`dracula`) and come back at the next start. The note bars are drawn with Cairo, so they
take the accent colour from `tutorial::accent_color()` and are drawn again when the
theme changes.

**Folders for the data.** Notes go to `Glib::get_user_data_dir()`, settings to
`Glib::get_user_config_dir()`. Both follow `XDG_DATA_HOME` and `XDG_CONFIG_HOME`, which is
how the tests run the program without touching real files.

## Reference

- Headers: `<gtkmm.h>`, `<algorithm>`, `<atomic>`, `<chrono>`, `<filesystem>`, `<format>`,
  `<fstream>`, `<print>`, `<sstream>`, `<string>`, `<thread>`, `<vector>`
- C++ standard: C++23 (`std::jthread`, `std::format`, `std::println`, `std::erase_if`,
  `std::ranges`)
- GTK classes: `Gtk::Paned`, `Gtk::ListView`, `Gtk::SignalListItemFactory`,
  `Gtk::SingleSelection`, `Gtk::SearchEntry`, `Gtk::TextView`, `Gtk::DrawingArea`,
  `Gtk::MenuButton`, `Gtk::AlertDialog`, `Gtk::FileDialog`, `Gtk::AboutDialog`,
  `Gtk::ProgressBar`, `Glib::Dispatcher`, `Gio::ListStore`, `Gio::Menu`
- CMake: `install`, `GNUInstallDirs`, `CPack` (DEB generator)
- Testing: CTest
