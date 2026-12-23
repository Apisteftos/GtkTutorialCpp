// Small text helpers without GTK code (tested in text_stats_test.cpp).
#pragma once

#include <cstddef>
#include <string_view>

namespace viewer {

// Number of lines. A last line without a line break counts too.
inline std::size_t count_lines(std::string_view text)
{
    std::size_t lines = 0;
    for (char c : text) {
        if (c == '\n') {
            ++lines;
        }
    }
    if (!text.empty() && text.back() != '\n') {
        ++lines;
    }
    return lines;
}

// Number of words. Words are separated by spaces, tabs or line breaks.
inline std::size_t count_words(std::string_view text)
{
    std::size_t words = 0;
    bool in_word = false;
    for (char c : text) {
        const bool space = c == ' ' || c == '\t' || c == '\n' || c == '\r';
        if (!space && !in_word) {
            ++words;
        }
        in_word = !space;
    }
    return words;
}

} // namespace viewer
