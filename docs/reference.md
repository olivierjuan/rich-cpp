# API Reference

The reference pages mirror the library's modules. Each lists the public types and entry points with their defining header.

- [Console](reference/console.md) — `rich::Console`, options, capture/screen/status contexts.
- [Text](reference/text.md) — `rich::text::Text`, `StyledText`.
- [Segment](reference/segment.md) — `rich::Segment`, line splitting, SGR generation.
- [Style](reference/style.md) — `rich::Style`, `parse_style_def`.
- [Color](reference/color.md) — `rich::Color`, color systems, downgrading.
- [Box](reference/box.md) — `box::` border styles.
- [Table](reference/table.md) — `rich::table::Table` and options.
- [Panel](reference/panel.md) — `rich::panel::Panel`.
- [Align](reference/align.md) — `rich::align::Align`.
- [Padding](reference/padding.md) — `rich::decorator::Padding`.
- [Columns](reference/columns.md) — `rich::decorator::Columns`.
- [Constrain](reference/constrain.md) — `rich::decorator::Constrain`.
- [Tree](reference/tree.md) — `rich::tree::Tree`.
- [Group](reference/group.md) — `rich::Group`.
- [Progress](reference/progress.md) — `Progress`, `ProgressTracker`, `track`.
- [Progress bar](reference/progress_bar.md) — `rich::ProgressBar`.
- [Live](reference/live.md) — `rich::live::Live`.
- [Status](reference/status.md) — `rich::status::Status`, spinner table.
- [Markdown](reference/markdown.md) — `rich::markdown::markdown`.
- [Syntax](reference/syntax.md) — `rich::highlight::Syntax`, lexers, themes.
- [Highlighter](reference/highlighter.md) — console highlighters.
- [JSON](reference/json.md) — `rich::json_view::json`.
- [Pretty](reference/pretty.md) — `rich::pretty`.
- [Inspect](reference/inspect.md) — `rich::inspect::Inspect`.
- [Traceback](reference/traceback.md) — `rich::traceback`.
- [Emoji](reference/emoji.md) — emoji names in markup.
- [Prompt](reference/prompt.md) — `rich::prompt`.
- [Theme](reference/theme.md) — `rich::Theme`, theme stack.
- [Logging](reference/logging.md) — `rich::logging::RichHandler`.

Internal helpers (wrap algorithms, measure plumbing, controls) are documented in the headers under `src/rich-cpp/`.
