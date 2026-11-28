# Console Protocol

Rich supports a simple protocol to add rich formatting capabilities to custom objects, so you can `print` your object with color, styles and formatting.

Use this for presentation, or to display additional debugging information that might be hard to parse from a typical `operator<<` or repr string.

## Render hooks

A type becomes renderable when two free functions are found for it by argument-dependent lookup (ADL):

- `render_item(const T&, const rich::Console&, const rich::Options&)` — returns the `std::vector<rich::Segment>` to display.
- `measure_item(const T&, const rich::Console&, const rich::Options&)` — returns `{min_width, max_width}`, the measurement pair.

```cpp
// my_widget.h
namespace my_app {

struct Widget {
    std::string label;
};

inline std::vector<rich::Segment> render_item(const Widget &w,
                                              const rich::Console &,
                                              const rich::Options &) {
    return {{w.label, rich::parse_style_def("bold cyan")},
            {"\n", rich::kNoneStyle()}};
}

inline std::pair<size_t, size_t> measure_item(const Widget &w,
                                              const rich::Console &,
                                              const rich::Options &) {
    size_t len = w.label.size();
    return {len, len};
}

} // namespace my_app
```

Print it by wrapping in `AnyRenderable`:

```cpp
my_app::Widget w{"Hello protocol"};
console.print(rich::AnyRenderable(w));
```

All built-in renderables — `Text`, `Table`, `Panel`, `Tree`, `Syntax`, `MarkdownRenderable`, `Layout`, ... — implement the same two hooks, which is why they are freely composable.

## Delegating

A custom type usually wraps an inner renderable and forwards:

```cpp
inline std::vector<rich::Segment> render_item(const MyTable &t,
                                              const rich::Console &c,
                                              const rich::Options &o) {
    return t.render(c, o); // MyTable::render builds and renders a Table
}
```

## Why segments

Segments are `(text, style)` runs — the terminal's atom of styled output. Returning segments (rather than a pre-formatted string) lets any container crop, wrap, justify and export the content correctly, including [HTML/SVG export](console.md).
