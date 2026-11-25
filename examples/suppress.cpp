// Counterpart of rich/examples/suppress.py — a traceback with "foreign"
// frames suppressed, like Python's rich.traceback.install(suppress=[click]).
// Divergences:
//   - no click library; the click frames are simulated by functions named
//     inner_click_*, and suppression is by symbol substring (C++ has no
//     module identity) instead of by imported module;
//   - no rich.traceback.install in C++; the styled traceback is built here
//     from traceback::capture_stack (same approach as exception.cpp).
#include <rich_core.h>
#include <panel/Panel.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include <Text.h>
#include <traceback/Traceback.h>

static const std::vector<std::string> suppress_symbols = {"inner_click"};

static void print_suppressed_traceback(rich::Console& con,
                                       const std::exception& e) {
    const auto frames = rich::traceback::capture_stack(32, 2);
    std::vector<rich::AnyRenderable> rows;
    for (const auto& f : frames) {
        bool suppressed = false;
        for (const auto& s : suppress_symbols)
            if (f.symbol.find(s) != std::string::npos) suppressed = true;
        if (suppressed) continue;
        char addr[32];
        std::snprintf(addr, sizeof addr, "0x%llX",
                      static_cast<unsigned long long>(f.address));
        rows.push_back(rich::AnyRenderable(rich::text::Text::from_markup(
            std::string("  [cyan]") + f.module + "[/cyan] [green]" + f.symbol +
                "[/green] [dim]" + std::string(addr) + "[/dim]")));
    }
    con.print(rich::AnyRenderable(
        rich::panel::Panel(
            rich::AnyRenderable(rich::Group(std::move(rows))),
            rich::panel::PanelOptions{
                .title = "Traceback (most recent call last):",
                .border_style = "red"})));
    con.print(std::string("[bold red]") + e.what());
}

// hello(): "1 / 0" before the greetings, exactly like the Python example.
static void hello(int count) {
    rich::Console console;
    (void)console;
    (void)count;
    throw std::runtime_error("ZeroDivisionError: division by zero");
}

// The click frames (simulated): the click.command wrapper around hello.
static void inner_click_command(int count) {
    hello(count);
}

int main() {
    rich::Console console;
    try {
        inner_click_command(1);
    } catch (const std::exception& e) {
        print_suppressed_traceback(console, e);
    }
    // The exception was handled (printed), like Python's examples which
    // end normally after print_exception.
    return 0;
}
