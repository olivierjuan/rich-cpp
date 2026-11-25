// Counterpart of rich/examples/fullscreen.py — a Rich "application" using
// Layout and Live.
// Divergences:
//   - Table.grid(expand=True).add_row(renderable, ...) — the C++ Table only
//     accepts markup-string cells, so the progress table is rendered with
//     the grid engine directly (same ProgressGrid helper as live_progress);
//   - the sponsor `message` wrapper grid (a grid table whose only cell is
//     the sponsor table itself) is omitted — rendering the sponsor table
//     directly is visually identical.
#include <rich_core.h>
#include <ctime>
#include <memory>
#include <panel/Align.h>
#include <panel/GridTable.h>
#include <panel/Layout.h>
#include <panel/Panel.h>
#include <panel/Padding.h>
#include <panel/Table.h>
#include <highlight/Syntax.h>
#include <string>
#include <vector>
#include <progress/Progress.h>
#include <box.h>
#include <Live.h>
#include "example_util.h"

using rich::layout::Layout;
using rich::layout::LayoutOptions;
using rich::progress::Progress;
using AnyColumn = rich::progress::Progress::AnyColumn;

static std::string ctime_string() {
    std::time_t t = std::time(nullptr);
    std::tm tm_now{};
#ifdef _WIN32
    localtime_s(&tm_now, &t);
#else
    localtime_r(&t, &tm_now);
#endif
    char buf[64];
    std::strftime(buf, sizeof buf, "%a %b %d %H:%M:%S %Y", &tm_now);
    return buf;
}

// Python datetime.now().ctime().replace(":", "[blink]:[/]")
static std::string blink_clock() {
    std::string out;
    for (char c : ctime_string()) out += (c == ':') ? std::string("[blink]:[/]") : std::string(1, c);
    return out;
}

// Displays the header with a clock (Python class Header).
struct Header {
};

std::vector<rich::Segment> render_item(const Header&, const rich::Console& con,
                                       const rich::Options& opt) {
    rich::table::TableOptions gopt;
    gopt.has_box = false;
    gopt.show_header = false;
    gopt.show_edge = false;
    gopt.padding_top = gopt.padding_right = gopt.padding_bottom = gopt.padding_left = 0;
    gopt.expand = true;
    rich::table::Table grid(gopt);
    grid.add_column(rich::table::ColumnOptions{.justify = rich::table::Justify::Center,
                                               .ratio = 1});
    grid.add_column(rich::table::ColumnOptions{.justify = rich::table::Justify::Right});
    grid.add_row({"[b]Rich[/b] Layout application", blink_clock()});
    return rich::AnyRenderable(rich::panel::Panel(
                                   rich::AnyRenderable(std::move(grid)),
                                   rich::panel::PanelOptions{.style = "white on blue"}))
        .render(con, opt);
}

std::pair<size_t, size_t> measure_item(const Header&, const rich::Console& con,
                                       const rich::Options& opt) {
    rich::table::TableOptions gopt;
    gopt.has_box = false;
    gopt.show_header = false;
    gopt.show_edge = false;
    gopt.expand = true;
    rich::table::Table grid(gopt);
    grid.add_column(rich::table::ColumnOptions{.justify = rich::table::Justify::Center,
                                               .ratio = 1});
    grid.add_column(rich::table::ColumnOptions{.justify = rich::table::Justify::Right});
    grid.add_row({"[b]Rich[/b] Layout application", blink_clock()});
    return rich::AnyRenderable(rich::panel::Panel(
                                   rich::AnyRenderable(std::move(grid)),
                                   rich::panel::PanelOptions{.style = "white on blue"}))
        .measure(con, opt);
}

// A one-row, two-cell grid table (Table.grid(expand=True).add_row(...)) with
// renderable cells (the C++ Table has no renderable rows).
struct ProgressGrid {
    std::vector<rich::AnyRenderable> cells;
    bool expand;
};

std::vector<rich::Segment> render_item(const ProgressGrid& g, const rich::Console& con,
                                       const rich::Options& opt) {
    std::vector<std::vector<std::optional<rich::AnyRenderable>>> rows;
    rows.push_back(std::vector<std::optional<rich::AnyRenderable>>(
        g.cells.begin(), g.cells.end()));
    rich::grid_detail::GridOptions gopt;
    gopt.expand = g.expand;
    return rich::grid_detail::render_grid_table(con, opt, rows, gopt);
}

std::pair<size_t, size_t> measure_item(const ProgressGrid& g, const rich::Console& con,
                                       const rich::Options& opt) {
    size_t w = 0;
    for (const auto& cell : g.cells)
        w = std::max(w, cell.measure(con, opt).second);
    return {w, w};
}

static rich::table::Table make_sponsor_grid() {
    // Table.grid(padding=1) — borderless grid, 1-cell padding, the first
    // column green + right aligned, the second no_wrap.
    rich::table::TableOptions opt;
    opt.has_box = false;
    opt.show_header = false;
    opt.show_edge = false;
    opt.padding_top = opt.padding_right = opt.padding_bottom = opt.padding_left = 1;
    opt.collapse_padding = true;
    opt.pad_edge = false;
    rich::table::Table t(opt);
    t.add_column(rich::table::ColumnOptions{.style = "green",
                                            .justify = rich::table::Justify::Right});
    t.add_column(rich::table::ColumnOptions{.no_wrap = true});
    t.add_row({"Twitter",
               "[u blue link=https://twitter.com/textualize]"
               "https://twitter.com/textualize"});
    t.add_row({"CEO",
               "[u blue link=https://twitter.com/willmcgugan]"
               "https://twitter.com/willmcgugan"});
    t.add_row({"Textualize",
               "[u blue link=https://www.textualize.io]"
               "https://www.textualize.io"});
    return t;
}

static rich::AnyRenderable make_sponsor_message() {
    auto sponsor = make_sponsor_grid();
    auto inner = rich::AnyRenderable(rich::align::Align(
        rich::AnyRenderable(std::move(sponsor)), rich::align::Justify::Center));
    auto group =
        rich::AnyRenderable(rich::Group(std::vector<rich::AnyRenderable>{
            rich::AnyRenderable(rich::StyledText{"\n"}), inner}));
    auto aligned = rich::AnyRenderable(rich::align::Align(
        group, rich::align::Justify::Center, "", rich::align::VAlign::Middle));
    return rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::decorator::Padding(std::move(aligned), 2, 1)),
        rich::panel::PanelOptions{.box = rich::box::ROUNDED,
                                  .title = "[b red]Thanks for trying out Rich!",
                                  .border_style = "bright_blue"}));
}

static const char* const RATIO_CODE = R"python(
def ratio_resolve(total: int, edges: List[Edge]) -> List[int]:
    sizes = [(edge.size or None) for edge in edges]

    # While any edges haven't been calculated
    while any(size is None for size in sizes):
        # Get flexible edges and index to map these back on to sizes list
        flexible_edges = [
            (index, edge)
            for index, (size, edge) in enumerate(zip(sizes, edges))
            if size is None
        ]
        # Remaining space in total
        remaining = total - sum(size or 0 for size in sizes)
        if remaining <= 0:
            # No room for flexible edges
            sizes[:] = [(size or 0) for size in sizes]
            break
        # Calculate number of characters in a ratio portion
        portion = remaining / sum((edge.ratio or 1) for _, edge in flexible_edges)

        # If any edges will be less than their minimum, replace size with the minimum
        for index, edge in flexible_edges:
            if portion * edge.ratio <= edge.minimum_size:
                sizes[index] = edge.minimum_size
                break
        else:
            # Distribute flexible space and compensate for rounding error
            # Since edge sizes can only be integers we need to add the remainder
            # to the following line
            _modf = modf
            remainder = 0.0
            for index, edge in flexible_edges:
                remainder, size = _modf(portion * edge.ratio + remainder)
                sizes[index] = int(size)
            break
    # Sizes now contains integers only
    return cast(List[int], sizes)
)python";

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    // make_layout
    auto layout = std::make_shared<Layout>(LayoutOptions{.name = "root"});
    layout->split_column(std::vector<Layout>{
        Layout(LayoutOptions{.name = "header", .size = 3}),
        Layout(LayoutOptions{.name = "main", .ratio = 1}),
        Layout(LayoutOptions{.name = "footer", .size = 7}),
    });
    layout->get("main").split_row(std::vector<Layout>{
        Layout(LayoutOptions{.name = "side"}),
        Layout(LayoutOptions{.name = "body", .ratio = 2, .minimum_size = 60}),
    });
    layout->get("side").split_column(std::vector<Layout>{
        Layout(LayoutOptions{.name = "box1"}), Layout(LayoutOptions{.name = "box2"})});

    // progress bars (shared through LiveRef)
    auto job_progress = std::make_shared<Progress>(std::vector<AnyColumn>{
        AnyColumn::of(std::make_shared<rich::progress::TextColumn>(
            rich::progress::TextColumn("{task.description}"))),
        AnyColumn::of(std::make_shared<rich::progress::SpinnerColumn>(
            rich::progress::SpinnerColumn())),
        AnyColumn::of(std::make_shared<rich::progress::BarColumn>(
            rich::progress::BarColumn())),
        AnyColumn::of(std::make_shared<rich::progress::TextColumn>(
            rich::progress::TextColumn(
                "[progress.percentage]{task.percentage:>3.0f}%")))});
    job_progress->set_get_time(rich_examples::steady_s);
    job_progress->add_task("[green]Cooking", 100.0, 0.0, true, true,
                           job_progress->now());
    job_progress->add_task("[magenta]Baking", 200.0, 0.0, true, true,
                           job_progress->now());
    job_progress->add_task("[cyan]Mixing", 400.0, 0.0, true, true,
                           job_progress->now());

    double total = 0.0;
    for (const auto& task : job_progress->tasks())
        total += task.total.value_or(0.0);

    auto overall_progress = std::make_shared<Progress>();
    overall_progress->set_get_time(rich_examples::steady_s);
    const auto overall_task =
        overall_progress->add_task("All Jobs", total, 0.0, true, true,
                                   overall_progress->now());

    // progress_table = Table.grid(expand=True).add_row(panels)
    ProgressGrid progress_grid{
        std::vector<rich::AnyRenderable>{
            rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::decorator::Padding(
                    rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                        overall_progress}),
                    2, 2)),
                rich::panel::PanelOptions{
                    .title = "Overall Progress", .border_style = "green"})),
            rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::decorator::Padding(
                    rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                        job_progress}),
                    2, 1)),
                rich::panel::PanelOptions{.title = "[b]Jobs",
                                          .border_style = "red"}))},
        /*expand=*/true};

    // syntax
    auto syntax = rich::highlight::Syntax(
        std::string(RATIO_CODE), "python", "monokai",
        rich::highlight::SyntaxOptions{.line_numbers = true});

    layout->get("header").update(rich::AnyRenderable(Header{}));
    layout->get("body").update(make_sponsor_message());
    layout->get("box2").update(rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(std::move(syntax)),
        rich::panel::PanelOptions{.border_style = "green"})));
    layout->get("box1").update(rich::AnyRenderable(rich::panel::Panel(
        layout->tree(), rich::panel::PanelOptions{.border_style = "red"})));
    layout->get("footer").update(rich::AnyRenderable(progress_grid));

    rich::live::Live live(
        rich::AnyRenderable(rich_examples::LiveRef<Layout>{layout}), 10.0,
        /*transient=*/false, std::cout, 0, /*screen=*/true);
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
        if (overall_progress->finished()) break;
        rich_examples::sleep_s(tick, args);
        for (const auto& task : job_progress->tasks())
            if (!task.finished())
                job_progress->advance(task.id, 1.0, job_progress->now());
        double completed = 0.0;
        for (const auto& task : job_progress->tasks())
            completed += task.completed;
        rich::progress::Progress::Update u;
        u.completed = completed;
        overall_progress->update(overall_task, u, overall_progress->now());
    }
    live.stop();
    return 0;
}
