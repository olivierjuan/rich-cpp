# rich::Highlighter — core/highlighter.h

- `class Highlighter` — base; implement `void highlight(rich::text::Text&) const`.
- Calling an highlighter on a string returns a styled `Text`: `console.print(rich::AnyRenderable(highlighter("some text")))`.
- `RegexHighlighter(std::vector<std::string> rules, std::string base_style = "")` — named captures `(?P<name>...)` map to `<base_style>.<name>` themes.
- `JSONHighlighter` — keys/values of JSON output.
- `NullHighlighter` — no-op, disables highlighting.
