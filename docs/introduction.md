# Introduction

Rich is a C++20 library for writing *rich* text (with color and style) to the terminal, and for displaying advanced content such as tables, markdown, and syntax highlighted code.

Use Rich to make your command line applications visually appealing and present data in a more readable way. Rich can also be a useful debugging aid by pretty printing and syntax highlighting data structures.

## Requirements

Rich works with macOS, Linux and Windows.

On Windows both the classic `cmd.exe` terminal and the modern VT processor (Windows Terminal) are supported; legacy consoles get a box-substitution pass so borders degrade gracefully. On POSIX terminals Rich uses standard ANSI escapes.

Rich requires a C++20 compiler (MSVC 19.3+, GCC 11+, Clang 13+) and has **no third-party dependencies** — the Unicode width tables, emoji names, color palette, box styles, spinner frames and markdown/syntax lexers are generated into the headers.

## Installation

Build and install with CMake:

```sh
cmake -S . -B build && cmake --build build && cmake --install build --prefix <prefix>
```

Downstream projects consume it with `find_package`:

```cmake
find_package(rich CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE rich::rich_core)
```

A Conan 2 recipe is included (`conan create .`); see [Getting Started](GETTING_STARTED.md) for packaging details.

## Quick Start

The quickest way to get up and running is to construct a [Console](console.md) and print a string containing [console markup](markup.md):

```cpp
#include <rich_core.h>

int main() {
    rich::Console console;
    console.print("[italic red]Hello[/italic red] World!");
    return 0;
}
```

Rich will perform some basic syntax [highlighting](highlighting.md) and format data structures to make them easier to read.

The next example demonstrates [console markup](markup.md) together with a [table](tables.md):

```cpp
rich::Console console;
console.rule("[bold blue]Star Wars Movies");
console.print(rich::markdown::markdown("Markdown _all_ the things"));
```

## Where to go next

- [Console API](console.md) — construction options, printing, logging, export.
- [Styles](style.md) and [Console Markup](markup.md) — coloring and styling text.
- [Tables](tables.md), [Panels](panel.md), [Progress](progress.md) — the display renderables.
- [Console Protocol](protocol.md) — make your own types printable.
