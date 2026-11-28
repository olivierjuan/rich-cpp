# Text

Rich's `rich::text::Text` class stores text along with styling information, and is one of the fundamental building blocks of the renderables.

A `Text` may be constructed from plain content plus a base [style](style.md):

```cpp
rich::text::Text t("Hello, ", rich::parse_style_def("bold"));
t.append("World!", rich::parse_style_def("red"));
console.print(rich::AnyRenderable(t));
```

## Markup rendering

`Text::from_markup` builds a styled text from a [console markup](markup.md) string:

```cpp
auto t = rich::text::Text::from_markup("Where there is a [bold cyan]Will[/bold cyan]");
console.print(rich::AnyRenderable(t));
```

## ANSI decoding

`Text::from_ansi` decodes a string containing ANSI escape sequences into styled runs, applying a base style under every run:

```cpp
auto t = rich::text::Text::from_ansi("\x1b[31mred\x1b[0m plain", base_style);
```

## Word wrapping

When rendered, text wraps at the console width (cell-aware, so East-Asian wide characters count as two cells). Overflow of words longer than the width is controlled by the render options (`overflow = "ellipsis"` by default for table columns, `"fold"` and `"crop"` are also available).

Justification of full lines follows `rich::text::Justify` (`Default`, `Left`, `Center`, `Right`, `Full`).

## StyledText

`rich::StyledText` is a markup string paired with an explicit trailing `end` (a newline by default, empty to suppress — the equivalent of Python's `end=""`):

```cpp
console.print(rich::AnyRenderable(rich::StyledText{"[bold]no trailing newline[/]", ""}));
```
