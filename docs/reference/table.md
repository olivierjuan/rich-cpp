# rich::table::Table — panel/table.h (grid_table.h)

- `Table(std::string title)` / `Table(TableOptions)` / `Table()` — construct; `TableOptions` carries `title`, `caption`, `box`, `show_header/footer`, `show_edge`, `show_lines`, `leading`, `expand`, styles and padding (see [Tables](../tables.md)).
- `add_column(ColumnOptions)` / `add_column(std::string header)` → `Table&` (chainable).
- `add_row(std::vector<std::string>)` / `add_row({...})` → `Table&`; cells parse [markup](../markup.md) inline.
- `ColumnOptions`: `header`, `footer`, `justify`, `vertical`, `overflow{"ellipsis"}`, `style`, `header_style`, `footer_style`, `no_wrap`, `width`, `min_width`, `max_width`, `ratio`.

`grid_table.h` implements the underlying grid measurement/layout shared with `Grid`-style layouts.
