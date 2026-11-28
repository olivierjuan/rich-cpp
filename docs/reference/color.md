# rich::Color — core/rich_core.h

- `struct Color` — one of: named (256 constants), 8-bit palette (`color(N)`), RGB triplet (`rgb(r,g,b)`), or `DEFAULT` (the terminal default).
- `Color::rgb(r, g, b)` / `Color::charcoal_rgb(index, &r, &g, &b)` — constructors/palette conversion.
- `name()` / `type_name()` / `repr()` — e.g. `"color(5)"`, `"rgb(175,0,255)"`.
- `parse_rgb_hex(hex)` — `"#af00ff"` → triplet.
- `parse_color_system(...)` / `downgrade_color(Color, ColorSystem)` — map a color to what the terminal supports.
- `enum class ColorSystem` — `STANDARD` (16), `EIGHT_BIT` (256), `TRUECOLOR` (16.7M), `WINDOWS`.
