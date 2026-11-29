<p align="center">
  <img src="docs/imgs/features.png" alt="Rich feature card" width="700">
</p>

# Rich for C++

<p align="center">
  <a href="https://github.com/olivierjuan/rich-cpp/actions/workflows/ci.yml"><img src="https://github.com/olivierjuan/rich-cpp/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/olivierjuan/rich-cpp/actions/workflows/docs.yml"><img src="https://github.com/olivierjuan/rich-cpp/actions/workflows/docs.yml/badge.svg" alt="Docs"></a>
  <a href="https://img.shields.io/badge/C%2B%2B-20-blue"><img src="https://img.shields.io/badge/C%2B%2B-20-blue" alt="C++20"></a>
  <a href="https://img.shields.io/badge/platforms-windows%20%7C%20linux%20%7C%20macos-green"><img src="https://img.shields.io/badge/platforms-windows%20%7C%20linux%20%7C%20macos-green" alt="platforms"></a>
  <a href="https://olivierjuan.github.io/rich-cpp/"><img src="https://img.shields.io/badge/docs-site-blue" alt="docs"></a>
</p>

Rich is a C++20 library for *rich* text and advanced formatting to the terminal. It provides an easy to use API for colored text (up to 16.7 million colors) with bold / italic / underline etc. and a number of more sophisticated formatting options, such as pretty-printing, tables, panels, trees, progress bars, status spinners, syntax highlighting, emoji, markdown rendering, and pretty tracebacks.

Rich is also a *framework* in that it implements a simple protocol which you may use to make custom objects renderable with advanced terminal formatting: implement `render_item` / `measure_item` for your type (found by ADL), and it becomes printable and composable through `AnyRenderable`.

> **Credit** — This project is a C++ port of [Rich for Python](https://github.com/Textualize/rich) by [Textualize](https://textualize.io). The original idea, API design, and behavior are those of the Python library; this repository is an independent C++20 implementation of it.

## Compatibility

Rich for C++ requires a C++20 compiler and runtime. Continuous integration covers MSVC (Windows x64), GCC 11+ (Ubuntu Linux x64) and Clang 13+ (macOS). On Windows 10+ the library drives the modern VT processor; on POSIX terminals it uses standard ANSI escapes.

The library has **zero third-party dependencies** — the full Unicode width tables, box styles, emoji names, color palette and markdown/syntax lexers are generated into the headers. Catch2 is used by the test suite only and is never linked into `rich_core`.

## Installing

**CMake**

Build and install with your favorite CMake generator, then consume it from any CMake project:

```sh
cmake -S . -B build -DRICH_BUILD_TESTS=OFF && cmake --build build && cmake --install build --prefix <prefix>
```

`-DRICH_BUILD_TESTS=OFF` skips the Catch2 test runner (the default is ON, and the tests need Catch2 — see [Testing](#testing)).

```cmake
find_package(rich CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE rich::rich_core)
```

**Conan 2**

```sh
conan create .
```

The recipe builds the library only (demo targets are skipped) and exposes the same `rich::rich_core` target; consumers add `requires = "rich/[>=0.0.1]"` with a profile at `compiler.cppstd=20`. See [docs/GETTING_STARTED.md](docs/GETTING_STARTED.md) for details.

## Rich Print

The first step to using Rich is to construct a `rich::Console` object. Its `print` method has an intentionally familiar interface: it word-wraps to the auto-detected terminal width, parses Rich markup, and accepts anything renderable — including `std::format` results.

```cpp
#include <rich_core.h>
#include <format>

int main() {
    rich::Console console;
    console.print("[bold red]Hello[/], [blue]World![/]");
    console.print(std::format("1 + 1 = {}", 2));
    return 0;
}
```

Here's an example of a more elaborate print:

![print](docs/imgs/print.png)

## Using the Console

Most applications will require one `Console` instance. The easiest way to manage your console instance would be to construct an instance at the module level and import it where needed.

Console markup is similar in syntax to [bbcode](https://en.wikipedia.org/wiki/BBCode):

```cpp
console.print("Where there is a [bold cyan]Will[/bold cyan] there [u]is a way[/u]");
console.rule("Chapter One");
```

![hello](docs/imgs/hello.png)

![markup](docs/imgs/will.png)

### Style definitions

Rich expects styles to be specified with a *style definition* string, which is an intuitive syntax that reads almost like English.

There are a few ways of specifying colors:

- The name of the color (one of 256 possible constants) e.g. `"magenta"`.
- A number between 0 and 255 (inclusive) which corresponds to one of the 256 possible constants above.
- A CSS hex style color, e.g. `#ff0000` or `#d75faf`.
- A CSS rgb style color, e.g. `rgb(215,95,175)`.

By itself, a color will set the *foreground* color. To set a *background* color, precede the color with the word `"on"`. For example `"red on white"`.

To set a style or attribute add one or more of the following words: `"bold"`, `"dim"`, `"italic"`, `"underline"`, `"blink"`, `"reverse"`, `"conceal"`, and `"strike"`. Style attributes and colors may appear in any order, so `"bold underline magenta on yellow"` has the same effect as `"on yellow magenta underline bold"`.

## Rich Inspect

`rich::inspect::Inspect` renders an object summary — signature, docstring, value panel and per-field rows — inside a panel, like Python's `rich.inspect`:

```cpp
rich::inspect::Inspect ins;
ins.title = "[b]Widget[/b]";
ins.doc = "A sample widget.";
ins.value_repr = "Widget()";
rich::inspect::Field count;
count.name = "count";
count.value = "3";
ins.fields.push_back(count);
console.print(rich::AnyRenderable(ins));
```

![inspect](docs/imgs/inspect.png)

## Logging

Rich has a `log` method which applies timestamp, level, source-file decorations, and theme-aware highlighting:

```cpp
rich::RegexHighlighter request_highlighter(
    {"^(?P<protocol>\\w+) (?P<method>\\w+) (?P<path>\\S+) (?P<result>\\w+) "
     "(?P<stats>\\[.+\\])$", "\\/(?P<filename>\\w+\\..{3,4})"},
    "req.");

rich::Theme theme({
    {"req.protocol", "dim bold green"},
    {"req.method", "bold cyan"},
    {"req.path", "magenta"},
    {"req.result", "yellow"},
});
auto theme_scope = console.use_theme(theme);

console.log({"Server starting..."});
console.log(rich::AnyRenderable(
    request_highlighter("HTTP GET /foo/bar/baz/egg.html 200 [0.57, 127.0.0.1:59076]")));
```

![log](docs/imgs/log.png)

## Tables

Rich can render flexible tables with unicode box characters. There are a large variety of formatting options for borders, styles, cell alignment and more.

```cpp
rich::table::Table t("Star Wars Movies");
t.add_column(rich::table::ColumnOptions{
    .header = "Released", .style = "cyan", .no_wrap = true});
t.add_column(rich::table::ColumnOptions{.header = "Title", .style = "magenta"});
t.add_column(rich::table::ColumnOptions{
    .header = "Box Office", .justify = rich::table::Justify::Right, .style = "green"});
t.add_row({"Dec 20 2019", "A Star Wars Story", "534,801,908"});
t.add_row({"May 25 2018", "Solo: A Star Wars Story", "393,151,347"});
t.add_row({"Dec 15 2017", "Star Wars VIII: The Last Jedi", "620,156,242"});

console.print(rich::AnyRenderable(rich::align::Align(
    rich::AnyRenderable(t), rich::align::Justify::Center)));
```

This will produce output something like the following:

![table](docs/imgs/table.png)

![table2](docs/imgs/table2.png)

## Progress

Rich can track and display progress for long running operations, with task totals, speed estimates and elapsed time:

```cpp
rich::progress::ProgressTracker tracker;
int task = tracker.add_task({.description = "Downloading", .total = 100});

rich::live::Live live(rich::AnyRenderable(tracker), /*refresh_per_second=*/10);
live.start();
for (int i = 0; i < 10; ++i)
    tracker.tick(task, 10);
live.stop();
```

For counting iterations of a loop, use the `track` range adapter:

```cpp
for (auto &x : rich::progress::track(tracker, "Summing")(items))
    sum += x;
```

![progress](docs/imgs/progress.png)

## Status

For shorter operations, a status message with spinner can be shown while the work runs:

```cpp
rich::status::Status status("Processing [bold]files[/]");
status.start(console);
// ... do some work ...
status.stop();
```

![status](docs/imgs/status.gif)

## Spinners

![spinners](docs/imgs/spinners.gif)

## Tree

Rich can render hierarchical trees with box-drawing guide lines and styled nodes:

```cpp
rich::tree::Tree tree("[bold bright_white]rich-cpp[/]");
auto &src = tree.add("[bold bright_blue]core[/]");
src.add("rich_core.h");
src.add("box.h");
src.add("text.h");
console.print(rich::AnyRenderable(tree));
```

![tree](docs/imgs/tree.png)

## Columns

`rich::panel::Columns` lays out renderables in neat columns, balancing widths across the console:

```cpp
std::vector<rich::AnyRenderable> panels;  // one panel per item
console.print(rich::AnyRenderable(rich::decorator::Columns(std::move(panels))));
```

![columns](docs/imgs/columns.png)

## Markdown

Rich can render markdown, and does a reasonable job of translating the formatting to the terminal:

```cpp
console.print(rich::markdown::markdown("# Rich for C++\n"
                                       "Markdown _all_ the things"));
```

![markdown](docs/imgs/markdown.png)

## Syntax Highlighting

Rich uses built-in lexers to implement syntax highlighting. Usage is similar to rendering markdown; construct a `Syntax` object and print it to the console. Here's an example:

```cpp
std::string code = "def loop_last(values):\n"
                   "    for value in values:\n"
                   "        yield value";
auto syntax = rich::highlight::Syntax(code, "python", "monokai",
    rich::highlight::SyntaxOptions{.line_numbers = true});
console.print(rich::AnyRenderable(syntax));
```

This will produce the following output:

![syntax](docs/imgs/syntax.png)

## Tracebacks

Rich renders pretty tracebacks for unhandled exceptions, with source context and styled frames:

```cpp
#include <traceback/traceback.h>

try {
    run();
} catch (const std::exception &e) {
    // Native stack frames (the two capture frames are skipped):
    const auto frames = rich::traceback::capture_stack(32, 2);
    std::vector<rich::AnyRenderable> rows;
    for (const auto &f : frames)
        rows.push_back(rich::AnyRenderable(rich::text::Text::from_markup(
            std::string("  [cyan]") + f.module + "[/cyan] [green]" +
            f.symbol + "[/green]")));
    console.print(rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::Group(std::move(rows))),
        rich::panel::PanelOptions{.title = "Traceback (most recent call last):",
                                  .border_style = "red"})));
    console.print(std::string("[bold red]") + e.what());
}
```

![traceback](docs/imgs/traceback.png)

## Export

Every renderable can be exported beyond the terminal: `console.export_text()` for plain text, `save_html` / `save_svg` for styled standalone documents, and the recording console (`ConsoleOptions::record`) can export full screen sessions.

## Testing

The suite is a Catch2 v3 binary: every case renders one scenario and compares the bytes with the golden output recorded from Python Rich (`tests/oracle_expected.h`). Catch2 comes from Conan and is test-only:

```sh
pip install conan
conan profile detect --force
conan install . -o "&:tests=True" -of build/conan --build=missing
cmake -B build -DCMAKE_TOOLCHAIN_FILE="$(find build/conan -name conan_toolchain.cmake -print -quit)"
cmake --build build --config Release
./build/test_runner          # or build/Release/test_runner.exe on Windows
```

## Documentation

Full documentation lives in [docs/index.md](docs/index.md) and is published at
[olivierjuan.github.io/rich-cpp](https://olivierjuan.github.io/rich-cpp/), mirroring the Python Rich documentation page by page:

The site is built with [MkDocs](mkdocs.yml) (`pip install -r requirements-docs.txt && mkdocs serve`); CI publishes it to GitHub Pages on every push to `main`.

- Guides: [introduction](docs/introduction.md), [Console API](docs/console.md), [styles](docs/style.md), [console markup](docs/markup.md), [text](docs/text.md), [highlighting](docs/highlighting.md), [pretty printing](docs/pretty.md), [logging handler](docs/logging.md), [tracebacks](docs/traceback.md), [prompts](docs/prompt.md).
- Renderables: [columns](docs/columns.md), [groups](docs/group.md), [markdown](docs/markdown.md), [padding](docs/padding.md), [panels](docs/panel.md), [progress](docs/progress.md), [syntax](docs/syntax.md), [tables](docs/tables.md), [tree](docs/tree.md), [live](docs/live.md), [layout](docs/layout.md).
- [Console protocol](docs/protocol.md) — make your own types renderable; [API reference](docs/reference.md) and [appendix](docs/appendix.md) (box styles, colors).
- [ROADMAP.md](ROADMAP.md) — the tier-by-tier feature roadmap and status.
- [FEATURE_MATRIX.md](FEATURE_MATRIX.md) — feature-by-feature comparison against Rich for Python.
- `examples/` — runnable counterparts of the Python `examples/` directory.
