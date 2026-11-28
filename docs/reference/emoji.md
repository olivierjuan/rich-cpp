# rich::emoji — core/emoji.h (emoji_table.h)

- Emoji substitution runs inside [markup](../markup.md) parsing (enabled by default): `console.print(":smiley: :vampire:")` → 😀 🧛.
- Names follow the Python Rich table (`smiley`, `thumbs_up`, `pile_of_poo`, ...); the generated `emoji_table.h` is the authoritative list (~3.3k entries).

`parse_markup(text, style, emoji = true, emoji_variant = "")` — the variant selects skin-tone/other variants where defined.
