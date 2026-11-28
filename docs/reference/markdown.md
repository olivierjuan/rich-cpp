# rich::markdown — markdown/markdown.h

- `markdown(std::string_view doc, bool hyperlinks = true)` → `AnyRenderable` — the entry point; print it directly.
- `struct MarkdownRenderable { std::string doc; bool hyperlinks; }` — the underlying renderable with `render`/`measure` and `render_item`/`measure_item` hooks.
- Constructs supported: headings, quotes, lists, fenced code (via [Syntax](syntax.md)), inline code, emphasis, links, rules, tables.
