# Tree

Rich's `rich::tree::Tree` class renders hierarchical lists with guide lines — ideal for directory structures or any nested data.

To render a tree, construct a `Tree` with a root label, add branches with `add`, and print it:

```cpp
#include <panel/tree.h>

rich::tree::Tree tree("[bold bright_white]rich-cpp[/]");
auto &src = tree.add("[bold bright_blue]core[/]");
src.add("rich_core.h");
src.add("box.h");
src.add("text.h");
auto &widgets = tree.add("[bold bright_blue]panel[/]");
widgets.add("panel.h");
widgets.add("table.h");
tree.add("[bold bright_yellow]CMakeLists.txt[/]");

rich::Console console;
console.print(rich::AnyRenderable(tree));
```

![Tree](imgs/tree.png)

Labels are strings parsed as [console markup](markup.md), or full renderables:

```cpp
auto &node = root.add(
    rich::AnyRenderable(rich::text::Text::from_markup("📁 Renderables")),
    rich::tree::Tree::Options{.guide_style = "red"});
```

## Options

`rich::tree::Tree::Options` is available on the root and every added node:

- `style` — the node label's style (inherits `"tree"` from the root by default).
- `guide_style` — the guide line style (inherits `"tree.line"`).
- `expanded` — whether this branch's children are shown.
- `hide_root` — draw the root's children without a root connector (Python's `hide_root`).

Guide lines connect children with box-drawing characters and adjust to the last child of each branch.
