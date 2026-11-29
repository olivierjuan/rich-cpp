# Console Markup

Rich supports a simple markup which you can use to insert color and styles virtually everywhere Rich would accept a string (e.g. `Console::print` and `Console::log`).

## Syntax

Console markup uses a syntax inspired by [bbcode](https://en.wikipedia.org/wiki/BBCode). If you write the [style](style.md) in square brackets, e.g. `[bold red]`, that style will apply until it is *closed* with a corresponding `[/bold red]`.

Here's a simple example:

```cpp
console.print("[bold red]alert![/bold red] Something happened");
```

If you don't close a style, it will apply until the end of the string. Which is sometimes convenient if you want to style a single line. For example:

```cpp
console.print("[bold italic yellow on red blink]This text is impossible to read");
```

There is a shorthand for closing a style. If you omit the style name from the closing tag, Rich will close the last style. For example:

```cpp
console.print("[bold red]Bold and red[/] not bold or red");
```

These markup tags may be used in combination with each other and don't need to be strictly nested. The following example demonstrates overlapping of markup tags:

```cpp
console.print("[bold]Bold[italic] bold and italic [/bold]italic[/italic]");
```

![Console markup](imgs/will.png)

## Errors

Rich throws `rich::MarkupError` if the markup contains one of the following errors:

- Mismatched tags, e.g. `"[bold]Hello[/red]"`.
- No matching tag for implicit close, e.g. `"no tags[/]"`.

## Emoji

Emoji codes may be used inline by writing the name between two colons:

```cpp
console.print(":smiley: :vampire: :pile_of_poo: :thumbs_up: :raccoon:");
```

This prints 😃 🧛 💩 👍 🦝. Emoji substitution is enabled by default wherever markup is parsed; see the generated `emoji_table.h` for the supported names.

Please use this feature wisely.

## Escaping square brackets

If you want to print text Rich would otherwise interpret as markup, avoid a literal `[` by building the string from plain `rich::text::Text` renderables, which never parse markup:

```cpp
console.print(rich::AnyRenderable(rich::text::Text("arrays are written a[i]")));
```
