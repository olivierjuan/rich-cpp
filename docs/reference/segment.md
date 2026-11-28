# rich::Segment — core/rich_core.h

- `struct Segment { std::string text; Style style; }` — a run of text sharing one style; the atom of all rendering.
- `split_and_crop_lines(segments, ...)` — crop/pad lines to the render width at cell boundaries.
- `struct SegmentLines` — segmented lines plus `new_lines` flag.
- `style_sgr(const Style&, ColorSystem, strip_color = false)` — build the ANSI escape sequence for a style.

Every renderable's `render_item` hook returns `std::vector<Segment>`; export to HTML/SVG re-renders the same segments.
