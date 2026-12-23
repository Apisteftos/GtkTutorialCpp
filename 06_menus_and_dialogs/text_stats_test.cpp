// Tests for text_stats.hpp. No window is needed.
// The program returns 0 when all checks pass.
#include <cstddef>
#include <print>
#include <string>

#include "text_stats.hpp"

static int failures = 0;

static void expect(const std::string& what, std::size_t got, std::size_t want)
{
    if (got != want) {
        std::println("FAIL {}: got {}, want {}", what, got, want);
        ++failures;
    }
}

int main()
{
    expect("lines of empty text", viewer::count_lines(""), 0);
    expect("one line without break", viewer::count_lines("hello"), 1);
    expect("one line with break", viewer::count_lines("hello\n"), 1);
    expect("two lines", viewer::count_lines("a\nb"), 2);
    expect("empty lines count", viewer::count_lines("a\n\nb\n"), 3);

    expect("words of empty text", viewer::count_words(""), 0);
    expect("only spaces", viewer::count_words("  \n\t "), 0);
    expect("one word", viewer::count_words("hello"), 1);
    expect("several words", viewer::count_words("one two  three\nfour"), 4);
    expect("tabs and returns", viewer::count_words("a\tb\r\nc"), 3);

    if (failures == 0) {
        std::println("text_stats_test: all checks passed");
    }
    return failures == 0 ? 0 : 1;
}
