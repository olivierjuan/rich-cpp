# Tracebacks

Rich renders pretty tracebacks: native stack frames, styled, in a panel headed "Traceback (most recent call last):", followed by the exception message.

## Capturing frames

`rich::traceback::capture_stack(max_frames, skip)` collects the current native stack as `Frame` records (`address`, `module`, `symbol` — the module/symbol resolved where the platform allows it):

```cpp
#include <traceback/traceback.h>

const auto frames = rich::traceback::capture_stack(32, 2); // skip capture frames
```

## Printing an exception

Combine the frames with a panel and the message, as in `examples/exception.cpp`:

```cpp
static void print_exception(rich::Console &con, const std::exception &e) {
    const auto frames = rich::traceback::capture_stack(32, 2);
    std::vector<rich::AnyRenderable> rows;
    for (const auto &f : frames)
        rows.push_back(rich::AnyRenderable(rich::text::Text::from_markup(
            std::string("  [cyan]") + f.module + "[/cyan] [green]" +
            f.symbol + "[/green]")));
    con.print(rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::Group(std::move(rows))),
        rich::panel::PanelOptions{.title = "Traceback (most recent call last):",
                                  .border_style = "red"})));
    con.print(std::string("[bold red]") + e.what());
}

try {
    divide_by(1000, 0);
} catch (const std::exception &e) {
    print_exception(console, e);
}
```

![Traceback](imgs/traceback.png)

## Quick print

For a bare trace of the current call stack without building a panel:

```cpp
rich::traceback::print_current_trace();
```

## Uncaught exceptions

Wrap your `main` body in a try/catch and route it through the same renderer to give every crash the pretty traceback treatment.
