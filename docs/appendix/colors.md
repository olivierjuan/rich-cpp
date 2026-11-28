# Colors

Rich supports the standard terminal color systems:

- **standard** — 8 colors with normal and bright variations (16 total).
- **256** — the 16 standard colors plus a fixed palette of 240 colors.
- **truecolor** — 16.7 million colors.

## Names and numbers

Style definitions accept the standard color names — `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white`, plus the `bright_*` variants. A palette index works too:

```cpp
console.print("[red]red[/red] [bright_cyan]bright cyan[/bright_cyan] [color(129)]palette 129[/color(129)]");
```

Numbers 0-255 map to the xterm-256 palette (`rich::Color::charcoal_rgb(index, r, g, b)` converts one to RGB when downgrading).

## Truecolor

CSS-style syntax selects any of the 16.7 million truecolors:

```cpp
console.print("[#af00ff]purple by hex[/]");
console.print("[rgb(175,0,255)]purple by rgb[/]");
```

## Backgrounds

Precede any color with `on` for a background, `"default"` resets to the terminal default:

```cpp
console.print("[red on white]danger[/]");
console.print("[default on default]terminal defaults[/]");
```

## Downgrading

When the detected terminal supports fewer colors than the style requests, `rich::downgrade_color(color, system)` picks the closest match — this happens automatically at render time.
