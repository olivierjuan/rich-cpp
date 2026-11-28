# Groups

`rich::Group` composes several renderables into one, stacked vertically:

```cpp
rich::Group rows({
    rich::AnyRenderable(rich::text::Text::from_markup("[bold]Header[/bold]")),
    rich::AnyRenderable(table),
    rich::AnyRenderable(tree),
});
console.print(rich::AnyRenderable(rows));
```

A group measures as the widest of its children, so it can go anywhere a single renderable would — inside a [panel](panel.md), a table cell, or a [layout](layout.md) region.

The `fit` flag (default true) sizes the group to its content rather than stretching to the console width.

## Composing with the pipe

Single decorators compose fluently with `operator|`, which wraps any renderable:

```cpp
console.print(rich::AnyRenderable(rich::text::Text("Hello"))
              | rich::decorator::pad(1)
              | rich::align::align(rich::align::Justify::Center));
```
