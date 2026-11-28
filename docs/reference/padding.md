# rich::decorator::Padding — panel/padding.h

- `Padding(AnyRenderable inner, size_t padding)` — symmetric padding.
- `pad(size_t)` — pipe factory:

```cpp
console.print(rich::AnyRenderable(rich::text::Text("space around"))
              | rich::decorator::pad(1));
```

Renderables that support padding directly (`Panel`, `Columns`, tables) expose `pad_top`/`pad_right`/`pad_bottom`/`pad_left` options instead.
