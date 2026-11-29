# Rich for C++ — Documentation

Welcome to Rich for C++! Rich is a C++20 library for writing *rich* text (with color and style) to the terminal, and for displaying advanced content such as tables, markdown, and syntax highlighted code.

Use Rich to make your command line applications visually appealing and present data in a more readable way. Rich can also be a useful debugging aid by pretty printing and syntax highlighting data structures.

> **Credit** — This project is a C++ port of [Rich for Python](https://github.com/Textualize/rich) by [Textualize](https://textualize.io). The original idea, API design, and behavior are those of the Python library; this repository is an independent C++20 implementation of it.

![Rich for C++](imgs/features.png)

## Contents

Core topics:

- [Introduction](introduction.md) — requirements, installation, quick start.
- [Console API](console.md) — the `Console` class, printing, logging, export.
- [Styles](style.md) — style definitions, colors and attributes.
- [Console Markup](markup.md) — the `[bold]bbcode-like[/bold]` markup language.
- [Text](text.md) — styled, word-wrapped text primitives.
- [Syntax Highlighting](highlighting.md) — highlighters for console output.
- [Pretty Printing](pretty.md) — rendering data structures.
- [Logging Handler](logging.md) — integrating with logging frameworks.
- [Tracebacks](traceback.md) — pretty stack traces for exceptions.
- [Prompts](prompt.md) — user input and confirmations.

Renderables:

- [Columns](columns.md)
- [Groups](group.md)
- [Markdown](markdown.md)
- [Padding](padding.md)
- [Panels](panel.md)
- [Progress](progress.md)
- [Syntax](syntax.md)
- [Tables](tables.md)
- [Tree](tree.md)
- [Live display](live.md)
- [Layout](layout.md)

Extending Rich:

- [Console Protocol](protocol.md) — make custom types renderable.

API Reference:

- [Reference index](reference.md)

Appendix:

- [Appendix](appendix.md) — box styles and colors.
