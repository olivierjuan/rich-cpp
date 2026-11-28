# Layout

`rich::layout::Layout` divides the terminal into regions which may be further subdivided — a full-screen arrangement of panels.

```cpp
#include <panel/layout.h>
#include <panel/panel.h>

rich::layout::Layout root;
root.split_row({
    rich::layout::Layout(rich::layout::LayoutOptions{.name = "side", .size = 20}),
    rich::layout::Layout(rich::layout::LayoutOptions{.name = "main"}),
});

root.get("side").update(rich::AnyRenderable(
    rich::panel::Panel(rich::AnyRenderable(rich::text::Text{"Side panel", {}}),
                       {.title = "Side", .width = 18, .height = 6})));
root.get("main").update(rich::AnyRenderable(
    rich::panel::Panel(rich::AnyRenderable(rich::text::Text{"Main area", {}}),
                       {.title = "Main", .width = 38, .height = 6})));

console.print(rich::AnyRenderable(root));
```

## Building a layout tree

- `split_row(children)` / `split_column(children)` — replace the layout's children with a horizontal or vertical split.
- `size` — a fixed cell size for the split direction; layouts without a size share the remaining space (`ratio` weights it proportionally).
- `get(name)` — navigate to a descendant by its `LayoutOptions::name`.
- `update(renderable)` — set what a region displays.

## Options

`rich::layout::LayoutOptions` includes `name` (for `get`), `size`/`ratio` in splits, `minimum_size`, and `visible` — invisible children take no space, like Python's `Layout(visible=False)`.

Regions are rendered with panels inside them to see the boundaries; combine with [Live](live.md) to redraw the arrangement as data changes.
