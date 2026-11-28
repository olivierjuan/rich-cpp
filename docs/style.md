# Styles

In various places in the Rich API you can set a "style" which defines the color of the text and various attributes such as bold, italic etc. A style may be given as a string containing a *style definition* or as a `rich::Style` object.

## Defining styles

A style definition is a string containing one or more words to set colors and attributes.

To specify a foreground color use one of the 256 standard color names (see the [appendix](appendix.md)). For example, to print "Hello" in magenta:

```cpp
console.print("Hello", rich::parse_style_def("magenta"));
// or via markup:
console.print("[magenta]Hello[/magenta]");
```

You may also use the color's number (an integer between 0 and 255) with the syntax `"color(<number>)"`. The following will give the equivalent output:

```cpp
console.print("[color(5)]Hello[/color(5)]");
```

Alternatively you can use a CSS-like syntax to specify a color with a `#` followed by three pairs of hex characters, or in RGB form with three decimal integers. The following two lines both print "Hello" in the same color (purple):

```cpp
console.print("[#af00ff]Hello[/]");
console.print("[rgb(175,0,255)]Hello[/]");
```

The hex and rgb forms allow you to select from the full *truecolor* set of 16.7 million colors.

> **Note:** some terminals only support 256 colors. Rich will pick the closest color it can if your color isn't available.

By itself, a color will change the *foreground* color. To specify a *background* color, precede the color with the word "on". For example, the following prints text in red on a white background:

```cpp
console.print("[red on white]DANGER![/red on white]");
```

You can also set a color with the word `"default"` which will reset the color to a default managed by your terminal software. This works for backgrounds as well, so the style of `"default on default"` is what your terminal starts with.

## Style attributes

You can set a style attribute by adding one or more of the following words:

- `"bold"` (or `"b"`) for bold text.
- `"dim"` for dim text.
- `"italic"` (or `"i"`) for italic text.
- `"underline"` (or `"u"`) for underlined text.
- `"blink"` for text that flashes (use this one sparingly).
- `"blink2"` for text that flashes rapidly (not supported by most terminals).
- `"reverse"` (or `"r"`) for text with foreground and background colors reversed.
- `"strike"` (or `"s"`) for text with a line through it.
- `"conceal"` for *concealed* text (not supported by most terminals).

Rich also supports the following styles, which are not well supported and may not display in your terminal:

- `"underline2"` (or `"uu"`) for doubly underlined text.
- `"frame"` for framed text.
- `"encircle"` for encircled text.
- `"overline"` (or `"o"`) for overlined text.

Style attributes and colors may be used in combination with each other, in any order. For example:

```cpp
console.print("Danger, Will Robinson!",
              rich::parse_style_def("blink bold red underline on white"));
```

## The Style object

`rich::Style` is the structured form of a style definition — the same fields as the words above (`bold`, `dim`, `italic`, `underline`, `reverse`, `strike`, `blink`, `blink2`, `conceal`, `underline2`, `frame`, `encircle`, `overline`) plus `link` for terminal hyperlinks. `parse_style_def(definition)` converts a definition string into a `Style`; `Style::definition()` converts back.

## Themes

Named styles (`"table.header"`, `"log.time"`, `"tree.line"`, ...) are resolved through the console's theme stack. `rich::Theme` maps style names to definitions:

```cpp
rich::Theme theme({
    {"req.method", "bold cyan"},
    {"req.path", "magenta"},
});
auto scope = console.use_theme(theme);
console.print("[req.method]GET[/req.method] [req.path]/index.html[/req.path]");
```

Themes inherit the console's defaults unless constructed with `inherit = false`. See [Console API](console.md) for the theme stack.
