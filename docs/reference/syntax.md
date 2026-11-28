# rich::highlight::Syntax — highlight/syntax.h

- `Syntax(code, lexer, theme, SyntaxOptions = {})` — a syntax-highlighted code block renderable.
- `SyntaxOptions`: `dedent`, `line_numbers{false}`, `start_line{1}`, `line_range_start`/`line_range_end`, `highlight_lines`, `code_width{0}`, `tab_size{4}`, `word_wrap{false}`, `indent_guides{false}`.
- `guess_lexer_for_filename(filename)` → `std::optional<std::string>` — extension table lookup (pygments parity).
- Themes in `syntax_themes.h`: pygments styles (`monokai`, `dracula`, ...) and ANSI themes (`ansi_dark`, `ansi_light`).

Lexers live in `syntax_lexers.h`; language detection for fences is in `syntax_file_guess.h`.
