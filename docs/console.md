# Console API

For complete control over terminal formatting, Rich offers a `rich::Console` class. Most applications will require a single Console instance, so you may want to create one at the module level or as a member of your top-level object:

```cpp
#include <rich_core.h>

rich::Console console;
```

The console object handles the mechanics of generating ANSI escape sequences for color and style. It will auto-detect the capabilities of the terminal and convert colors if necessary.

## Construction

A console writes to `std::cout` by default. You can pass a different stream plus a set of options:

```cpp
std::ostringstream oss;
rich::ConsoleOptions opts;
opts.width = 60;    // render width (default 80, or auto-detected on a TTY)
opts.height = 6;    // 0 = auto-detect
opts.record = true; // record output for export_text/export_html/export_svg

rich::Console console(oss, opts);
```

Other options include `ascii_only` (force ASCII-safe output) and `safe_box` (substitute box characters on legacy Windows consoles).

## Attributes

The console exposes the render properties:

- `width()` / `height()` — the current render dimensions.
- `is_terminal()` — whether output goes to a terminal.
- `is_interactive()`, `is_dumb_terminal()` — capability probes.
- `no_color()` — true when color output is disabled (honors `NO_COLOR`).
- `legacy_windows()` — true when the legacy Windows substitution applies.

## Printing

To write rich content to the terminal use the `print` method. Strings are rendered as [console markup](markup.md); renderables (anything supporting the [protocol](protocol.md)) are printed via `AnyRenderable`:

```cpp
console.print("[blue underline]Looks like a link");
console.print(std::format("1 + 1 = {}", 2));
console.print(rich::AnyRenderable(table));
```

![Rich Print](imgs/print.png)

`rule` prints a horizontal line with an optional title:

```cpp
console.rule("[bold blue]Chapter One");
```

`out` prints raw text without markup parsing, `line(n)` prints blank lines, and `print_json` pretty-prints a JSON string:

```cpp
console.out("plain text, no markup");
console.print_json(R"({"a": 1, "b": [2, 3]})");
```

## Logging

`log` writes messages with a time/source grid, like Python's console logging:

```cpp
console.log({"Server starting..."});
console.log({"Serving on http://127.0.0.1:8000"});
console.log(rich::AnyRenderable(highlighter("HTTP GET /foo/bar 200 [0.57]")));
```

Messages may be [highlighted](highlighting.md) and themes applied with `use_theme`. `LogOptions` controls the time format, level, path display and locals rendering. See the [logging handler](logging.md) page for integrating with logging frameworks.

## Status and screen control

`status(description)` returns an RAII scope that displays a spinner while it is alive:

```cpp
{
    auto status = console.status("Working...");
    // ... long work ...
} // spinner cleared here
```

Additional terminal controls: `set_alt_screen(bool)`, `set_window_title(string)`, `screen(...)` (a context that hides the cursor and clears on exit), `pager(...)` (diverts output through a pager), and `input(prompt, markup, password)` for reading user input.

## Export

With `record = true` the console records everything printed, and you can export it:

```cpp
std::string text = console.export_text();
console.save_html("report.html");           // styled standalone HTML
console.save_svg("report.svg", /*clear=*/true, /*title=*/"Rich");
```

`capture()` is an RAII scope that diverts `print`/`log` output into a buffer without writing it to the stream:

```cpp
auto capture = console.capture();
console.print("captured, not shown");
std::string text = capture.get();
```

## Theme stack

Styles referenced by name (`"table.header"`, `"log.time"`, ...) are resolved through a theme stack:

```cpp
rich::Theme theme({{"warning", "bold red"}});
auto scope = console.use_theme(theme); // pushed; popped at scope end
console.print("this uses [warning]the new style[/]");
```

`push_theme` / `pop_theme` give the same control without the RAII scope.
