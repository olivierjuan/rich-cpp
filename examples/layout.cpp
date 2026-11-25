// Counterpart of rich/examples/layout.py — a dynamic Layout.
// Divergence: the Clock renderable (re-renders the current time on every
// Live refresh) is a small local struct, like in Python.
#include <rich_core.h>
#include <ctime>
#include <memory>
#include <panel/Align.h>
#include <panel/Layout.h>
#include <Text.h>
#include <Live.h>
#include "example_util.h"

// Renders the time in the center of the screen (Python class Clock).
struct Clock {
};

std::vector<rich::Segment> render_item(const Clock&, const rich::Console& con,
                                       const rich::Options& opt) {
    std::time_t t = std::time(nullptr);
    std::tm tm_now{};
#ifdef _WIN32
    localtime_s(&tm_now, &t);
#else
    localtime_r(&t, &tm_now);
#endif
    char buf[64];
    std::strftime(buf, sizeof buf, "%a %b %d %H:%M:%S %Y", &tm_now);
    auto text = rich::text::Text(buf, rich::parse_style_def("bold magenta"));
    text.set_justify(rich::text::Justify::Center);
    return rich::AnyRenderable(std::move(text)).render(con, opt);
}

std::pair<size_t, size_t> measure_item(const Clock&, const rich::Console& con,
                                       const rich::Options&) {
    return {8, con.active_width()};
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    auto layout = std::make_shared<rich::layout::Layout>();
    layout->split_column(std::vector<rich::layout::Layout>{
        rich::layout::Layout(rich::layout::LayoutOptions{.name = "header",
                                                         .size = 1}),
        rich::layout::Layout(rich::layout::LayoutOptions{.name = "main",
                                                         .ratio = 1}),
        rich::layout::Layout(rich::layout::LayoutOptions{.name = "footer",
                                                         .size = 10})});
    layout->get("main").split_row(std::vector<rich::layout::Layout>{
        rich::layout::Layout(rich::layout::LayoutOptions{.name = "side"}),
        rich::layout::Layout(rich::layout::LayoutOptions{.name = "body",
                                                         .ratio = 2})});
    layout->get("side").split_column(std::vector<rich::layout::Layout>{
        rich::layout::Layout(), rich::layout::Layout()});
    layout->get("body").update(rich::AnyRenderable(rich::align::Align(
        rich::AnyRenderable(rich::text::Text(
            "This is a demonstration of rich.Layout\n\nHit Ctrl+C to exit")),
        rich::align::Justify::Center, "", rich::align::VAlign::Middle)));
    layout->get("header").update(rich::AnyRenderable(Clock{}));

    rich::live::Live live(
        rich::AnyRenderable(rich_examples::LiveRef<rich::layout::Layout>{
            layout}),
        /*refresh_per_second=*/4.0, /*transient=*/false, std::cout, 0,
        /*screen=*/true);
    live.start();

    const double tick = 1.0;
    long iterations = 0;
    const long max_iterations =
        args.max.count() > 0
            ? static_cast<long>(
                  static_cast<double>(args.max.count()) / 1000.0 / args.scale)
            : -1;
    for (;; ++iterations) {
        if (max_iterations >= 0 && iterations >= max_iterations) break;
        rich_examples::sleep_s(tick, args);
    }
    live.stop();
    return 0;
}
