# rich::Group — core/rich_core.h

- `Group()` / `Group(std::vector<AnyRenderable>, bool fit = true)` — stack renderables vertically.
- `renderables` — the member vector; append before printing.

Measurement = the widest child; `fit = false` stretches to the render width. Groups nest inside panels, table cells, layouts and other groups:

```cpp
rich::Group rows({rich::AnyRenderable(text), rich::AnyRenderable(table)});
console.print(rich::AnyRenderable(std::move(rows)));
```
