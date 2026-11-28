# rich::Style — core/rich_core.h

- `struct Style` — attributes `bold`, `dim`, `italic`, `underline`, `reverse`, `strike`, `blink`, `blink2`, `conceal`, `underline2`, `frame`, `encircle`, `overline`; a `Color` pair (foreground/background); `link` for terminal hyperlinks.
- `truthy()` — false for the default/null style.
- `definition()` — render back to a style definition string.
- `parse_style_def(std::string_view)` — parse a [style definition](../style.md) (`"bold underline magenta on yellow"`).
- `kNoneStyle()` — the shared null style.

## rich::Color

- `Color` — named, 8-bit (`color(N)`), RGB (`rgb(r,g,b)`), or default; `name()`, `repr()`.
- `parse_rgb_hex(hex)`; `downgrade_color(Color, ColorSystem)` — closest match for the terminal; `Color::charcoal_rgb(index, &r, &g, &b)` — palette index to RGB.
