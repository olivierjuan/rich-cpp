# rich::text::Text — core/text.h

- `struct Text { std::string content; Style style; }` — a styled, word-wrapping text renderable.
- `Text::from_markup(std::string_view)` — parse [console markup](../markup.md) into styled spans.
- `Text::from_ansi(const std::string&, const Style & = {})` — decode ANSI escape sequences, base style under every run.
- `append(const std::string&, const Style &)` — add a styled run.
- `struct StyledText { std::string content; std::string end{"\n"}; }` — markup string with explicit trailing end (empty = no newline).
- `enum class Justify { Default, Left, Center, Right, Full }`.

Rendering wraps at the render width (cell-aware for wide characters); measurement returns `{longest word, widest line}`.

Related: `rich::repr` (Python-accurate `repr(float)` / quoted-string reprs used by pretty printing).
