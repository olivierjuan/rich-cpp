# rich::Theme — core/rich_core.h

- `Theme()` — defaults; `Theme(const std::map<std::string, std::string> &definitions, bool inherit = true)`.
- `config()` — dump the theme as a definition string.
- `console.push_theme(theme, inherit = true)` / `pop_theme()` / `console.use_theme(theme, inherit = true)` → RAII `ThemeScope`.
- `default_styles()` — the built-in named styles (`table.header`, `table.title`, `log.time`, `tree`, `tree.line`, `bar.finished`, ...).

Named styles referenced in [markup](../markup.md) resolve through the theme stack; a miss falls back to the console default theme.
