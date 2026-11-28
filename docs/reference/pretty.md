# rich::pretty — core/pretty.h

- `struct Node` — a pretty-tree node: `key_repr`, `value_repr`, `open_brace`, `close_brace`, `empty`, `children`.
- `render(const Node&, size_t max_width, indent_size = 4, expand_all = false)` → `std::string`.
- `scalar_repr(...)` — Python-style reprs for bool/char/int/float/string.

`repr.h` provides the exact `repr(float)` and quoted-string formatting rules that back the scalar reprs.
