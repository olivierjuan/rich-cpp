# rich::decorator::Constrain — panel/constrain.h

- `Constrain` — clamps a renderable to a fixed width.
- `constrain(size_t width)` — pipe factory:

```cpp
console.print(rich::AnyRenderable(wide_renderable)
              | rich::decorator::constrain(40));
```

Height/ratio constraints for full panels are set via `PanelOptions::width`/`height` and `Layout` splits.
