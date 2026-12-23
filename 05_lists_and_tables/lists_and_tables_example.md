# 05 - Lists and tables

## Goal

Show many rows of data. A book list uses `Gtk::ColumnView`, which is the GTK 4
table. You learn the model-view idea: the data lives in a list model, and a chain
of models adds search, sorting and selection. The view only draws what it is given.

## Screenshot

![Book list](screenshot.png)

## Build and run

From the repository root:

```bash
cmake -S 05_lists_and_tables -B build/05_lists_and_tables
cmake --build build/05_lists_and_tables
./build/05_lists_and_tables/lists_and_tables
```

## Code

### `main.cpp`

```cpp
// ============================================================
// 05 - Lists and tables
//
// A book list with Gtk::ColumnView. The data lives in a list model
// (Gio::ListStore). A model chain adds a search filter, sorting and
// a selection on top of it. The view only draws what the model says.
// ============================================================

#include <gtkmm.h>

#include <format>
#include <functional>
#include <string>

#include "style.hpp"

// === EXAMPLE 1 ===
// One row of the table is an object. Glib::Property makes the values
// readable by GTK, so sorters and filters can use them by name.
class Book : public Glib::Object {
public:
    Glib::Property<Glib::ustring> title;
    Glib::Property<Glib::ustring> author;
    Glib::Property<int> year;
    Glib::Property<Glib::ustring> genre;

    static Glib::RefPtr<Book> create(const Glib::ustring& title, const Glib::ustring& author,
                                     int year, const Glib::ustring& genre)
    {
        return Glib::make_refptr_for_instance(new Book(title, author, year, genre));
    }

    // The GType is created together with the first object.
    static GType gtype() { return G_OBJECT_TYPE(create("", "", 0, "")->gobj()); }

protected:
    Book(const Glib::ustring& t, const Glib::ustring& a, int y, const Glib::ustring& g)
    : Glib::ObjectBase(typeid(Book)), Glib::Object(),
      title(*this, "title", t), author(*this, "author", a),
      year(*this, "year", y), genre(*this, "genre", g)
    {
    }
};

class BookWindow : public Gtk::ApplicationWindow {
public:
    BookWindow()
    {
        tutorial::load_style();

        set_title("Books");
        set_default_size(720, 460);
        set_titlebar(m_header);

        // === EXAMPLE 2 ===
        // The model: a ListStore holds the books.
        m_store = Gio::ListStore<Book>::create();
        add_book("Alice's Adventures in Wonderland", "Lewis Carroll", 1865, "Fantasy");
        add_book("Around the World in Eighty Days", "Jules Verne", 1872, "Adventure");
        add_book("Dracula", "Bram Stoker", 1897, "Horror");
        add_book("Emma", "Jane Austen", 1815, "Romance");
        add_book("Frankenstein", "Mary Shelley", 1818, "Horror");
        add_book("Great Expectations", "Charles Dickens", 1861, "Novel");
        add_book("Jane Eyre", "Charlotte Bronte", 1847, "Novel");
        add_book("Moby-Dick", "Herman Melville", 1851, "Adventure");
        add_book("The Picture of Dorian Gray", "Oscar Wilde", 1890, "Novel");
        add_book("The Time Machine", "H. G. Wells", 1895, "Science fiction");
        add_book("Treasure Island", "Robert Louis Stevenson", 1883, "Adventure");
        add_book("Wuthering Heights", "Emily Bronte", 1847, "Novel");

        // === EXAMPLE 3 ===
        // The columns. Each column has a title, a function that gives the
        // cell text, and a sorter. Clicking the header sorts the table.
        const GType type = Book::gtype();
        auto title_expr = Gtk::PropertyExpression<Glib::ustring>::create(type, "title");
        auto author_expr = Gtk::PropertyExpression<Glib::ustring>::create(type, "author");
        auto year_expr = Gtk::PropertyExpression<int>::create(type, "year");
        auto genre_expr = Gtk::PropertyExpression<Glib::ustring>::create(type, "genre");

        add_column("Title", [](const Book& b) { return std::string(b.title.get_value()); },
                   Gtk::StringSorter::create(title_expr), true);
        add_column("Author", [](const Book& b) { return std::string(b.author.get_value()); },
                   Gtk::StringSorter::create(author_expr), true);
        add_column("Year", [](const Book& b) { return std::to_string(b.year.get_value()); },
                   Gtk::NumericSorter<int>::create(year_expr));
        add_column("Genre", [](const Book& b) { return std::string(b.genre.get_value()); },
                   Gtk::StringSorter::create(genre_expr));

        // === EXAMPLE 4 ===
        // The model chain: store -> filter (search) -> sorter -> selection.
        // Each step wraps the one before it.
        m_title_filter = Gtk::StringFilter::create(title_expr);
        m_author_filter = Gtk::StringFilter::create(author_expr);
        auto any_filter = Gtk::AnyFilter::create();
        any_filter->append(m_title_filter);
        any_filter->append(m_author_filter);
        m_filtered = Gtk::FilterListModel::create(m_store, any_filter);

        auto sorted = Gtk::SortListModel::create(m_filtered, m_view.get_sorter());
        m_selection = Gtk::SingleSelection::create(sorted);
        m_view.set_model(m_selection);
        m_view.set_show_column_separators(true);
        m_view.set_show_row_separators(true);

        // === EXAMPLE 5 ===
        // React to the search entry and to the selected row.
        m_search.set_placeholder_text("Search title or author");
        m_search.set_hexpand(true);
        m_search.signal_search_changed().connect(sigc::mem_fun(*this, &BookWindow::on_search));
        m_header.set_title_widget(m_search);

        m_selection->property_selected().signal_changed().connect(
            sigc::mem_fun(*this, &BookWindow::update_info));
        m_filtered->signal_items_changed().connect(
            [this](guint, guint, guint) { update_info(); });

        // Layout: the table in a scrolled card, a line of text below.
        m_scroll.set_child(m_view);
        m_scroll.set_vexpand(true);
        m_scroll.add_css_class("list-card");
        m_scroll.set_overflow(Gtk::Overflow::HIDDEN); // clip the rows to the rounded corners

        m_info.set_halign(Gtk::Align::START);
        m_info.add_css_class("dim");

        m_root.set_margin(18);
        m_root.append(m_scroll);
        m_root.append(m_info);
        set_child(m_root);

        update_info();
    }

private:
    void add_book(const Glib::ustring& title, const Glib::ustring& author, int year,
                  const Glib::ustring& genre)
    {
        m_store->append(Book::create(title, author, year, genre));
    }

    // Builds a text column. The factory creates one Label per visible row
    // ("setup") and fills it with the text of a book ("bind").
    void add_column(const Glib::ustring& title, std::function<std::string(const Book&)> text,
                    const Glib::RefPtr<Gtk::Sorter>& sorter, bool expand = false)
    {
        auto factory = Gtk::SignalListItemFactory::create();
        factory->signal_setup().connect([](const Glib::RefPtr<Gtk::ListItem>& item) {
            auto* label = Gtk::make_managed<Gtk::Label>();
            label->set_halign(Gtk::Align::START);
            label->set_ellipsize(Pango::EllipsizeMode::END);
            label->add_css_class("cell");
            item->set_child(*label);
        });
        factory->signal_bind().connect([text](const Glib::RefPtr<Gtk::ListItem>& item) {
            auto book = std::dynamic_pointer_cast<Book>(item->get_item());
            auto* label = dynamic_cast<Gtk::Label*>(item->get_child());
            label->set_text(text(*book));
        });

        auto column = Gtk::ColumnViewColumn::create(title, factory);
        column->set_sorter(sorter);
        column->set_expand(expand);
        column->set_resizable(true);
        m_view.append_column(column);
    }

    void on_search()
    {
        const Glib::ustring text = m_search.get_text();
        m_title_filter->set_search(text);
        m_author_filter->set_search(text);
    }

    void update_info()
    {
        auto book = std::dynamic_pointer_cast<Book>(m_selection->get_selected_item());
        const guint count = m_filtered->get_n_items();
        if (book) {
            m_info.set_label(std::format("{} of {} books. Selected: {} ({})", count,
                                         m_store->get_n_items(), std::string(book->title.get_value()),
                                         book->year.get_value()));
        } else {
            m_info.set_label(std::format("{} of {} books.", count, m_store->get_n_items()));
        }
    }

    Gtk::HeaderBar m_header;
    Gtk::SearchEntry m_search;
    Gtk::Box m_root{Gtk::Orientation::VERTICAL, 12};
    Gtk::ScrolledWindow m_scroll;
    Gtk::ColumnView m_view;
    Gtk::Label m_info;

    Glib::RefPtr<Gio::ListStore<Book>> m_store;
    Glib::RefPtr<Gtk::StringFilter> m_title_filter;
    Glib::RefPtr<Gtk::StringFilter> m_author_filter;
    Glib::RefPtr<Gtk::FilterListModel> m_filtered;
    Glib::RefPtr<Gtk::SingleSelection> m_selection;
};

int main(int argc, char* argv[])
{
    auto app = Gtk::Application::create("org.example.gtktutorial.books");
    return app->make_window_and_run<BookWindow>(argc, argv);
}
```

### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(lists_and_tables LANGUAGES CXX)

include(${CMAKE_CURRENT_SOURCE_DIR}/../common/GtkTutorial.cmake)

add_tutorial_example(lists_and_tables main.cpp)
```

## Explanation

**Model and view.** A `Gtk::ColumnView` does not own any data. It asks a model
for items and draws them. The data is a `Gio::ListStore<Book>`. A `Book` is a
`Glib::Object` with `Glib::Property` members, so GTK can read the values by name.

**The model chain.** Each model wraps the one before it:

1. `ListStore`: all books.
2. `FilterListModel`: keeps the books that match the search text.
3. `SortListModel`: orders them. It uses the sorter of the column view, which
   always follows the column header you clicked.
4. `SingleSelection`: remembers the selected row. This is the model given to the
   view with `set_model`.

**Columns and factories.** A `Gtk::ColumnViewColumn` has a title and a factory.
The factory builds the cells. `signal_setup` runs once for every widget that is
needed (here a `Label`). `signal_bind` runs whenever a widget shows another book,
so it sets the text. The view only creates widgets for the visible rows and
reuses them while scrolling, which keeps long lists fast.

**Sorting.** A column gets a sorter with `set_sorter`. `StringSorter` and
`NumericSorter` read a property of the book through a `PropertyExpression`, so
years are ordered as numbers, not as text. Click a header once for ascending
order and again for descending.

**Searching.** Two `StringFilter` objects look at title and author. An
`AnyFilter` shows a row if at least one of them matches. The `SearchEntry` in the
header bar updates the search text with its `search_changed` signal, which waits
a short moment after typing.

**Resizing.** The two text columns use `set_expand(true)` and take the extra
width, the table sits in a `ScrolledWindow`, and long text is cut with an
ellipsis instead of widening the window.

## Reference

- Headers: `<gtkmm.h>`, `<format>`, `<functional>`, `<string>`
- C++ standard: C++23
- GTK classes: `Gtk::ColumnView`, `Gtk::ColumnViewColumn`,
  `Gtk::SignalListItemFactory`, `Gtk::ListItem`, `Gtk::FilterListModel`,
  `Gtk::SortListModel`, `Gtk::SingleSelection`, `Gtk::StringFilter`,
  `Gtk::AnyFilter`, `Gtk::StringSorter`, `Gtk::NumericSorter`,
  `Gtk::PropertyExpression`, `Gtk::SearchEntry`, `Gtk::ScrolledWindow`
- Other: `Gio::ListStore`, `Glib::Object`, `Glib::Property`
