// Counterpart of rich/examples/spinners.py — animate all 73 spinners in a
// Columns layout. Infinite loop; --max <s> bounds it, --scale scales the
// tick (the spinner frame advance itself always uses the real clock, like
// Python's time.monotonic()).
#include <rich_core.h>
#include <algorithm>
#include <memory>
#include <panel/Columns.h>
#include <panel/Panel.h>
#include <string>
#include <vector>
#include <Text.h>
#include <Live.h>
#include <Status.h>
#include <Repr.h>
#include "example_util.h"

// All spinners as one renderable (Python: Columns([Spinner(name,
// text=Text(repr(name), "green")) for name in sorted(SPINNERS)],
// column_first=True, expand=True)). The Spinners are kept in a shared
// vector so frame state (start_time) persists across Live refreshes.
struct Spinners {
    std::vector<std::string> names;
    std::shared_ptr<std::vector<rich::status::Spinner>> spinners;

    Spinners() {
        auto defs = rich::status::spinner_defs();
        for (const auto& d : defs) names.push_back(d.name);
        std::sort(names.begin(), names.end());
        spinners = std::make_shared<std::vector<rich::status::Spinner>>();
        spinners->reserve(names.size());
        for (const auto& name : names)
            spinners->emplace_back(name);
    }
};

std::vector<rich::Segment> render_item(const Spinners& s, const rich::Console& con,
                                       const rich::Options& opt) {
    (void)con;
    const double now = rich_examples::steady_s();
    std::vector<rich::AnyRenderable> items;
    for (size_t i = 0; i < s.names.size(); ++i) {
        const std::string frame = (*s.spinners)[i].render(now);
        rich::text::Text line(frame);
        line.append(" " + rich::repr::py_repr_string(s.names[i]),
                    rich::parse_style_def("green"));
        items.push_back(rich::AnyRenderable(std::move(line)));
    }
    rich::decorator::Columns columns(
        items, rich::decorator::Columns::Options{.column_first = true,
                                             .expand = true});
    return columns.render(con, opt);
}

std::pair<size_t, size_t> measure_item(const Spinners& s, const rich::Console& con,
                                       const rich::Options& opt) {
    (void)s;
    const auto m = con.active_width();
    return {m, m};
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    Spinners all_spinners;
    auto panel = rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(all_spinners),
        rich::panel::PanelOptions{.title = "Spinners", .border_style = "blue"}));

    rich::live::Live live(panel, 20.0);
    live.start();
    const double tick = 0.1;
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
