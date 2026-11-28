# Padding

`rich::decorator::Padding` wraps a renderable with blank space. The `pad` factory composes with the pipe operator:

```cpp
#include <panel/padding.h>

console.print(rich::AnyRenderable(rich::text::Text("Padded on all sides"))
              | rich::decorator::pad(2));
```

`pad(n)` applies symmetric padding of `n` cells on every side (top, right, bottom, left). For asymmetric padding construct `Padding` directly with the four amounts, or set the `pad_top` / `pad_right` / `pad_bottom` / `pad_left` options on renderables that support them (`Panel`, `Columns`).

Padding is frequently used between a renderable and its panel:

```cpp
console.print(rich::AnyRenderable(rich::text::Text::from_markup("[bold]Title[/bold]"))
              | rich::decorator::pad(1)
              | rich::panel::panel({.title = "Boxed", .show_border = true}));
```
