# rich::tree::Tree — panel/tree.h

- `Tree(std::string label, Options = {})` — root; label parses [markup](../markup.md).
- `Tree(AnyRenderable label, Options = {})` — renderable root.
- `add(label, Options = {})` → `Tree&` — add a child (string or renderable label).
- `Options { style, guide_style, expanded{true}, hide_root{false} }` — inheritable: a node without explicit styles inherits the root's (`"tree"` / `"tree.line"`).
