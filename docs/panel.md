# Panels

Rich's `rich::panel::Panel` class draws a box around content — useful for emphasizing text, or framing any other renderable.

```cpp
#include <panel/panel.h>

console.print(rich::AnyRenderable(rich::panel::Panel(
    rich::AnyRenderable(rich::text::Text::from_markup("[bold]Just a panel[/bold]")))));
```

Because a panel is a renderable, it composes with the pipe; the `panel({...})` factory takes its options inline:

```cpp
console.print(rich::AnyRenderable(rich::text::Text("Where there is a Will"))
              | rich::decorator::pad(1)
              | rich::panel::panel({.title = "Features", .show_border = true}));
```

## Options

`rich::panel::PanelOptions` mirrors Python's `Panel(...)` arguments:

- `title` — drawn on the top border; `subtitle` on the bottom border.
- `show_border` (default true) — hide it to keep just the padding.
- `width` — fixed width (0 = stretch to console width), `height` — fixed height (0 = fit content).
- `box` — the [box style](appendix.md) (default `box::ROUNDED`).
- `safe_box` — force the legacy-Windows substitution on or off.
- `expand` (default true) — stretch to the available width.
- `style` — applied to border + contents; `border_style` — added onto the borders only.

`Panel::fit(renderable, options)` sizes the panel exactly to its content.
