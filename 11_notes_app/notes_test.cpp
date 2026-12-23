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
