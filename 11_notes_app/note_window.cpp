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
