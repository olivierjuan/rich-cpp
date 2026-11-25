// Counterpart of rich/examples/exception.py — print a styled traceback of
// a C++ exception.
// Divergences:
//   - ZeroDivisionError is modeled as std::runtime_error;
//   - the traceback lists native stack frames (traceback::capture_stack:
//     module + symbol + address) instead of Python source lines;
//   - print_exception(extra_lines=...) / show_locals=... have no C++
//     equivalent (no source lines / local variables available) and are
//     ignored.
#include <rich_core.h>
#include <panel/Panel.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include <Text.h>
#include <traceback/Traceback.h>

static std::string py_float(double v) {
    if (v == std::floor(v) && std::fabs(v) < 1e15) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.1f", v);
        return buf;
    }
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.10g", v);
    return buf;
}

static double divide_by(double number, double divisor) {
    if (divisor == 0.0)
        throw std::runtime_error("ZeroDivisionError: division by zero");
    return number / divisor;
}

static void print_exception(rich::Console& con, const std::exception& e) {
    const auto frames = rich::traceback::capture_stack(32, 2);
    std::vector<rich::AnyRenderable> rows;
    for (const auto& f : frames) {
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

static void divide_all(const std::vector<std::pair<double, double>>& divides) {
    for (const auto& [number, divisor] : divides) {
        rich::Console console;
        std::string msg = "dividing " + py_float(number) + " by " + py_float(divisor);
        console.print(msg);
        try {
            const double result = divide_by(number, divisor);
            console.print(" = " + py_float(result));
        } catch (const std::exception&) {
            print_exception(console,
                            std::runtime_error("ZeroDivisionError: division by zero"));
        }
    }
}

int main() {
    const std::vector<std::pair<double, double>> DIVIDES = {
        {1000, 200}, {10000, 500}, {1, 0}, {0, 1000000}, {3.1427, 2},
        {888, 0}, {std::ldexp(1.0, 32), std::ldexp(1.0, 16)}};
    divide_all(DIVIDES);
    return 0;
}
