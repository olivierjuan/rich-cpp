# rich::Console — core/rich_core.h

- `Console(std::ostream &os = std::cout, ConsoleOptions = {})`
- `print(const AnyRenderable &)` / `print(std::string_view markup)` / `out(text, end)` / `line(count)`
- `rule(title)` — horizontal rule with optional markup title.
- `log(std::initializer_list<std::string_view>, LogOptions = {})` / `log(const AnyRenderable&, LogOptions = {})`
- `print_json(std::string_view)` — pretty-print JSON.
- `input(prompt, markup = true, password = false, bool *eof = nullptr)` — read a line.
- `capture()` → RAII `Capture` (`.get()`); `screen(hide_cursor, style)` → `ScreenContext`; `pager(p, styles, links)`; `status(description, spinner = "dots", speed = 0)` → RAII `StatusContext`.
- `set_alt_screen(bool)`, `set_window_title(std::string)`, `set_live(Live&)`, `clear_live()`.
- `push_render_hook(shared_ptr<RenderHook>)` / `pop_render_hook()`.
- `reconfigure(ConsoleOptions)` — update options at runtime.
- `push_theme(Theme, inherit = true)` / `pop_theme()` / `use_theme(Theme, inherit = true)` → `ThemeScope`.
- `export_text()`; `export_html(inline_styles, theme, clear, code_format)`; `export_svg(title, unique_id, theme, clear, font_aspect, code_format)`; `save_text/save_html/save_svg(path, clear, ...)`.
- Properties: `width()`, `height()`, `is_terminal()`, `is_dumb_terminal()`, `is_interactive()`, `no_color()`, `legacy_windows()`, `ascii_only()`, `safe_box()`.

`ConsoleOptions`: `width{80}`, `height{0}` (auto), `record{false}`, `ascii_only{false}`, `safe_box{true}`, `legacy_windows`.

`LogOptions`: `show_time{true}`, `show_path{false}`, `path`, `omit_repeated_times{true}`, `time_format{"[%H:%M:%S]"}`, `show_level{false}`, `level`, `level_style`.
