# rich::align — panel/align.h

- `enum class Justify { Left, Center, Right }`.
- `Align(rich::AnyRenderable inner, Justify, std::string style = "", ...)` — justify within the render width.
- `align(Justify, width = 0, pad = true)` — pipe factory:

```cpp
console.print(rich::AnyRenderable(table)
              | rich::align::align(rich::align::Justify::Center));
```

(Note: this panel-level `Justify` is distinct from `rich::text::Justify`, which adds `Default`/`Full` for text.)
