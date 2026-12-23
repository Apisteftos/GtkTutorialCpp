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
