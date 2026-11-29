# Markdown

Rich can render markdown, and does a reasonable job of translating the formatting to the terminal.

To render markdown, call `rich::markdown::markdown` with a markdown string and print the result:

```cpp
#include <markdown.h>

console.print(rich::markdown::markdown(
    "# Heading\n"
    "> A quote\n>\n"
    "- item _one_\n"
    "- item two\n\n"
    "Some `inline code` and [a link](https://example.com)"));
```

![Markdown](imgs/markdown.png)

The second argument, `hyperlinks` (default true), toggles terminal hyperlinks for markdown links where the terminal supports them.

## Supported constructs

Headings, quotes, lists (ordered, unordered, nested), code fences, inline code, emphasis (`*italic*`, `**bold**`, `_italic_`, `__bold__`), links, horizontal rules and tables are translated to styled terminal output — headings as boxed or ruled titles, code blocks [syntax highlighted](syntax.md), and emphasis mapped to the italic/bold styles.

For full control over the parsed document, `rich::markdown::MarkdownRenderable` exposes the renderable directly; the `markdown(...)` factory is a convenience wrapper around it.
