# Syntax

Rich can render syntax highlighted *code* using built-in lexers and themes (a port of the Pygments interface used by Python Rich).

To render code, construct a `rich::highlight::Syntax` with the source, the lexer name, the theme, and options — then print it:

```cpp
#include <highlight/syntax.h>

std::string code =
    "def loop_last(values):\n"
    "    for value in values:\n"
    "        yield value";

auto syntax = rich::highlight::Syntax(code, "python", "monokai",
    rich::highlight::SyntaxOptions{.line_numbers = true});

console.print(rich::AnyRenderable(syntax));
```

![Syntax](imgs/syntax.png)

## Options

`rich::highlight::SyntaxOptions` mirrors Python's `Syntax(...)` arguments:

- `dedent` — strip common leading whitespace.
- `line_numbers` — render a numbered gutter.
- `start_line` — first line number shown.
- `line_range_start` / `line_range_end` — restrict rendering to a range.
- `highlight_lines` — lines drawn highlighted.
- `code_width` — fixed code width (0 = fill the console).
- `tab_size` (default 4), `word_wrap`, `indent_guides`.

## Lexers and guessing

The lexer may be given by name (`"python"`, `"cpp"`, ...). When you only have a filename, `rich::highlight::guess_lexer_for_filename(filename)` picks the lexer from the file-extension table, like `pygments.lexers.guess_lexer_for_filename`:

```cpp
std::optional<std::string> lexer = rich::highlight::guess_lexer_for_filename("main.cpp");
```

## Themes

Themes are Pygments-compatible style tables; built-ins include `monokai`, `dracula`, and the ANSI themes (`ansi_dark`, `ansi_light`) that reuse the terminal palette. The console's own theme stack is unaffected — syntax themes color the code block only.
