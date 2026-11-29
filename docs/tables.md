# Tables

Rich's `rich::table::Table` class offers a variety of ways to render tabular data to the terminal.

To render a table, construct a `Table` object, add columns with `add_column`, and rows with `add_row` — then print it:

```cpp
#include <panel/table.h>

rich::table::Table table(rich::table::TableOptions{.title = "Star Wars Movies"});

table.add_column(rich::table::ColumnOptions{
    .header = "Released", .justify = rich::table::Justify::Right,
    .style = "cyan", .no_wrap = true});
table.add_column(rich::table::ColumnOptions{.header = "Title", .style = "magenta"});
table.add_column(rich::table::ColumnOptions{
    .header = "Box Office", .justify = rich::table::Justify::Right, .style = "green"});

table.add_row({"Dec 20, 2019", "Star Wars: The Rise of Skywalker", "$952,110,690"});
table.add_row({"May 25, 2018", "Solo: A Star Wars Story", "$393,151,347"});
table.add_row({"Dec 15, 2017", "Star Wars Ep. V111: The Last Jedi", "$1,332,539,889"});
table.add_row({"Dec 16, 2016", "Rogue One: A Star Wars Story", "$1,332,439,889"});

rich::Console console;
console.print(rich::AnyRenderable(table));
```

![Table](imgs/table.png)

![Table, 70 columns](imgs/table2.png)

`add_column` / `add_row` return the table, so calls chain fluently.

## Column options

`rich::table::ColumnOptions` mirrors `Table.add_column(...)`:

- `header` / `footer` — the title texts.
- `justify` — cell justification (`Left`, `Center`, `Right`), `vertical` — cell vertical alignment.
- `style`, `header_style`, `footer_style` — content and title styles.
- `overflow` — long-cell behavior (default `"ellipsis"`; `"fold"`, `"crop"` also available).
- `no_wrap` — disable word wrap in the column.
- `width`, `min_width`, `max_width` — fixed or clamped column widths.
- `ratio` — proportional width weighting when the table expands.

## Table options

`rich::table::TableOptions` mirrors the `Table(...)` constructor:

- `title` / `caption` — texts above and below the table (centered by default via `title_justify` / `caption_justify`).
- `box` — the [box style](appendix.md) (default `box::ROUNDED`); `has_box = false` for no border.
- `show_header` / `show_footer` — draw the title rows.
- `show_edge`, `show_lines` — outer border and inner row separators.
- `leading` — blank rows between data rows.
- `expand` — stretch to the full console width.
- `style`, `border_style`, `header_style` (`"table.header"`), `footer_style`, `title_style`, `caption_style`.
- `padding_top` / `right` / `bottom` / `left`, `collapse_padding`, `pad_edge` — cell padding.

## Footers

Enable `show_footer` and add the footer texts with `ColumnOptions::footer`; footers share the column layout with the headers.
