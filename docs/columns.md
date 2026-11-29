# Columns

Rich's `rich::decorator::Columns` class displays renderables in balanced columns, re-flowing to fill the terminal width — the way Python's `rich.columns.Columns` does.

To use it, construct a `Columns` with a vector of renderables and print it:

```cpp
#include <panel/columns.h>

std::vector<rich::AnyRenderable> panels;
for (const auto &file : files)
    panels.push_back(rich::AnyRenderable(
        rich::text::Text::from_markup("[green]" + file + "[/green]")));

console.print(rich::AnyRenderable(
    rich::decorator::Columns(std::move(panels))));
```

![Columns](imgs/columns.png)

## Options

`rich::decorator::Columns::Options` mirrors the Python keyword arguments:

- `pad_top` / `pad_right` / `pad_bottom` / `pad_left` — cell padding (default 1 right/left, like Python `padding=(0,1)`).
- `width` — a fixed width for each column.
- `expand` — stretch the columns to fill the available width.
- `equal` — make all columns equal width.
- `column_first` — fill columns top-to-bottom before moving right.
- `right_to_left` — render items right to left.
- `align` — vertical alignment within cells.
- `title` — a centered title above the columns.
- `max_columns` — cap the number of columns (C++-only).
