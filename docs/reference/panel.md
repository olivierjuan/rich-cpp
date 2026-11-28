# rich::panel — panel/panel.h

- `struct PanelOptions { title, subtitle, show_border{true}, width{0}, height{0}, box{ROUNDED}, safe_box, expand{true}, style, border_style }`
- `Panel(AnyRenderable inner, PanelOptions = {})` — full-width frame.
- `Panel::fit(AnyRenderable, PanelOptions)` — shrink to the content.
- `panel({...})` — pipe factory: `renderable | panel({.title = "..."})`.
- `render_item` / `measure_item` hooks — printable and composable anywhere.

```cpp
console.print(rich::AnyRenderable(rich::panel::Panel(
    rich::AnyRenderable(rich::text::Text::from_markup("[bold]Hello[/bold]")),
    {.title = "Panel", .border_style = "blue"})));
```
