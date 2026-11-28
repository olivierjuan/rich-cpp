# Pretty Printing

Rich can render arbitrary data structures in a readable form with `rich::pretty`. Python objects are not available in C++, so the pretty tree is built explicitly with `rich::pretty::Node` — a generic node with key/value reprs and children (the same shape Python's repr of dicts, lists and objects produces).

## Building a tree

```cpp
#include <pretty.h>

using rich::pretty::Node;

Node n;
n.open_brace = "{";
n.close_brace = "}";
n.empty = "{}";

Node pair;
pair.key_repr = "'jsonrpc'";
pair.value_repr = "'2.0'";
n.children.push_back(pair);

Node params;
params.key_repr = "'params'";
params.open_brace = "[";
params.close_brace = "]";
for (int v : {1, 2, 4}) {
    Node item;
    item.value_repr = std::to_string(v);
    params.children.push_back(item);
}
n.children.push_back(params);
```

## Rendering

`rich::pretty::render(node, max_width)` renders the tree to a string, wrapping long collections onto multiple lines with indent guides:

```cpp
std::string text = rich::pretty::render(n, 80);      // insert into a table cell
console.print(rich::AnyRenderable(rich::text::Text(text)));
```

- `max_width` — at what width collections expand onto several lines.
- `indent_size` — spaces per nesting level (default 4).
- `expand_all` — expand every collection, never single-line it.

## Scalar reprs

`rich::pretty::scalar_repr` formats C++ scalars the way Python's `repr` does — `True`/`False` for bools, quoted strings with escapes, and Python-style float formatting for `double` (see also `rich::repr` for the exact `repr(float)` rules).
