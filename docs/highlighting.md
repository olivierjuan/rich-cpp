# Syntax Highlighting / Highlighters

Rich can apply *highlighting* to console output: patterns are matched against the text and styled with named styles resolved through the [theme](console.md) stack. This is distinct from [Syntax](syntax.md), which renders syntax-highlighted *code* blocks.

## RegexHighlighter

`rich::RegexHighlighter` applies a list of regex rules to the text. Captures named `(?P<name>...)` map to the style `<base_style>.<name>`:

```cpp
rich::RegexHighlighter request_highlighter(
    {"^(?P<protocol>\\w+) (?P<method>\\w+) (?P<path>\\S+) (?P<result>\\w+) "
     "(?P<stats>\\[.+\\])$", "\\/(?P<filename>\\w+\\..{3,4})"},
    "req.");

rich::Theme theme({
    {"req.method", "bold cyan"},
    {"req.path", "magenta"},
    {"req.result", "yellow"},
});
auto scope = console.use_theme(theme);

console.print(rich::AnyRenderable(
    request_highlighter("HTTP GET /foo/bar/baz/egg.html 200 [0.57, 127.0.0.1:59076]")));
```

The call operator returns a `Text` with the matched spans styled — print it, `log` it, or embed it in any other renderable.

## Built-in highlighters

- `rich::RegexHighlighter` — rule-based, as above.
- `rich::JSONHighlighter` — marks up JSON keys and values.
- `rich::NullHighlighter` — disables highlighting.

## Custom highlighters

Subclass `rich::Highlighter` and implement `highlight`:

```cpp
class NumberHighlighter : public rich::Highlighter {
public:
    void highlight(rich::text::Text &text) const override {
        // find numbers in text.content and set styles on spans
    }
};
```

Apply it the same way: `console.print(rich::AnyRenderable(my_highlighter("some text")))`.
