// Tests for settings.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <filesystem>
#include <locale>
#include <fstream>
#include <print>
#include <string>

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

    // Round trip: what is saved can be loaded again.
    const auto folder = std::filesystem::temp_directory_path() / "gtktutorial_settings_test";
    std::filesystem::remove_all(folder);
    const auto file = folder / "sub" / "settings.conf";

    app::Settings original;
    original.dark = true;
    original.text_size = 31;
    original.greeting = "Good morning = welcome";
    original.width = 1700;
    original.height = 500;

    expect("save creates the folder and file", app::save(original, file));
    const app::Settings loaded = app::load(file);
    expect("dark survives", loaded.dark);
    expect("text size survives", loaded.text_size == 31);
    expect("greeting with '=' survives", loaded.greeting == "Good morning = welcome");
    expect("size survives", loaded.width == 1700 && loaded.height == 500);
    std::filesystem::remove_all(folder);

    // A missing file gives the defaults.
    const app::Settings missing = app::load(folder / "none.conf");
    expect("missing file gives defaults", missing.text_size == app::Settings{}.text_size && !missing.dark);

    // Broken input does no harm.
    const app::Settings broken = app::from_text("nonsense\nunknown=5\ntext_size=abc\ndark=1\n");
    expect("broken lines are ignored", broken.dark);
    expect("invalid number keeps the default", broken.text_size == app::Settings{}.text_size);

    // Values are kept in range.
    expect("text size too small", app::from_text("text_size=2\n").text_size == app::min_text_size);
    expect("text size too large", app::from_text("text_size=999\n").text_size == app::max_text_size);
    expect("window size too small", app::from_text("width=1\n").width == 200);

    // Line breaks cannot break the file.
    app::Settings multiline;
    multiline.greeting = "one\ntwo";
    expect("line break becomes a space", app::from_text(app::to_text(multiline)).greeting == "one two");

    // Windows line endings are accepted.
    expect("CRLF line endings", app::from_text("greeting=Hi\r\ntext_size=12\r\n").greeting == "Hi");

    if (failures == 0) {
        std::println("settings_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
