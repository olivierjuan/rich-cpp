# Box styles

Renderables with borders take a `box::Box` constant (`src/rich-cpp/core/box.h`), the port of Python's `rich.box`:

| Constant | Look |
| :--- | :--- |
| `box::ASCII` | plain ASCII `-`, `\|`, `+` |
| `box::ASCII2` | ASCII with outer double lines |
| `box::ASCII_DOUBLE_HEAD` | ASCII, double header rule |
| `box::SQUARE` | solid box-drawing square corners |
| `box::SQUARE_DOUBLE_HEAD` | square, double header rule |
| `box::MINIMAL` | horizontal rules only |
| `box::MINIMAL_HEAVY_HEAD` | minimal, heavy header rule |
| `box::MINIMAL_DOUBLE_HEAD` | minimal, double header rule |
| `box::SIMPLE` | header + underline only |
| `box::SIMPLE_HEAD` | header underline only |
| `box::SIMPLE_HEAVY` | heavy header underline |
| `box::HORIZONTALS` | horizontal rules between rows |
| `box::ROUNDED` | rounded corners (default) |
| `box::HEAVY` | thick lines |
| `box::HEAVY_EDGE` | thick edges, thin inside |
| `box::HEAVY_HEAD` | thick header, thin inside |
| `box::DOUBLE` | double lines throughout |
| `box::DOUBLE_EDGE` | double edge, single inside |

Usage:

```cpp
rich::table::TableOptions opts;
opts.box = box::DOUBLE;            // outer border + inner rules doubled
rich::panel::PanelOptions po;
po.box = box::SQUARE;
```

The `DOUBLE` box (or `ASCII2` on terminals without box-drawing characters) is what Python Rich uses for its README tables: a double outer border with single inner rules.

When the console detects a legacy Windows console and `safe_box` is enabled, box characters are substituted with ASCII equivalents automatically (`box_substitute` in `box.h`).
