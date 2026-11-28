# box::Box — core/box.h

Border styles for tables and panels (see the [appendix](../appendix/box.md) for the full table):

```cpp
box::ASCII, box::ASCII2, box::ASCII_DOUBLE_HEAD,
box::SQUARE, box::SQUARE_DOUBLE_HEAD,
box::MINIMAL, box::MINIMAL_HEAVY_HEAD, box::MINIMAL_DOUBLE_HEAD,
box::SIMPLE, box::SIMPLE_HEAD, box::SIMPLE_HEAVY,
box::HORIZONTALS, box::ROUNDED, box::HEAVY, box::HEAVY_EDGE, box::HEAVY_HEAD,
box::DOUBLE, box::DOUBLE_EDGE, box::MARKDOWN
```

- `is_ascii(const Box&)` — true when the box uses ASCII characters only.
- `box_substitute(const Box&, legacy_windows, ascii_only, safe_box)` — the automatic substitution pass.

`TableOptions::box` / `PanelOptions::box` default to `box::ROUNDED`.
