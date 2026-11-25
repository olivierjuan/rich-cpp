// Counterpart of rich/examples/recursive_error.py — Rich tracebacks for
// recursion errors, with frames excluded in the middle (max_frames=20).
// Divergence: a real C++ stack overflow is not catchable, so the recursion
// is depth-controlled (25 levels, like the Python recursion limit scaled
// down) and raises std::runtime_error with the RecursionError message.
#include <rich_core.h>
#include <panel/Panel.h>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include <Text.h>
#include <traceback/Traceback.h>

static void foo(int n);

static void bar(int n) {
    static int depth = 0;
    if (++depth >= 25) {
        --depth;
        throw std::runtime_error(
            "RecursionError: maximum recursion depth exceeded (Python "
            "recursion limit)");
    }
    foo(n);
}

static void foo(int n) {
    bar(n);
}

int main() {
    rich::Console console;
    try {
        foo(1);
    } catch (const std::exception& e) {
        // Python: console.print_exception(max_frames=20) — show the first
        // and last max_frames/2 frames, excluding the middle.
        constexpr int max_frames = 20;
        const auto frames = rich::traceback::capture_stack(64, 2);
        const size_t half = static_cast<size_t>(max_frames / 2);
        const size_t shown = std::min(frames.size(), 2 * half);
        const size_t head = std::min(half, shown);
        const size_t tail = shown - head;
        const size_t excluded = frames.size() - shown;

        auto frame_row = [](const rich::traceback::Frame& f) -> rich::AnyRenderable {
            char addr[32];
            std::snprintf(addr, sizeof addr, "0x%llX",
                          static_cast<unsigned long long>(f.address));
            return rich::AnyRenderable(rich::text::Text::from_markup(
                std::string("  [cyan]") + f.module + "[/cyan] [green]" +
                    f.symbol + "[/green] [dim]" + std::string(addr) + "[/dim]"));
        };

        std::vector<rich::AnyRenderable> rows;
        for (size_t i = 0; i < head; ++i) rows.push_back(frame_row(frames[i]));
        if (excluded > 0)
            rows.push_back(rich::AnyRenderable(rich::text::Text(
                std::string("  ") + std::to_string(excluded) +
                    " frames excluded",
                rich::parse_style_def("dim"))));
        for (size_t i = 0; i < tail; ++i)
            rows.push_back(frame_row(frames[frames.size() - tail + i]));

        console.print(rich::AnyRenderable(
            rich::panel::Panel(
                rich::AnyRenderable(rich::Group(std::move(rows))),
                rich::panel::PanelOptions{
                    .title = "Traceback (most recent call last):",
                    .border_style = "red"})));
        console.print(std::string("[bold red]") + e.what());
    }
    // The exception was handled (printed), like Python's examples which
    // end normally after print_exception.
    return 0;
}
