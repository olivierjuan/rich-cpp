// Counterpart of rich/examples/live_progress.py — multiple Progress
// instances in a single Live display.
// Divergence: Python builds the layout with Table.grid().add_row(panels);
// the C++ Table only accepts markup-string cells, so the same grid is
// rendered directly with the grid engine (rich::grid_detail::render_grid_table)
// through a small renderable.
#include <rich_core.h>
#include <panel/Panel.h>
#include <panel/Padding.h>
#include <panel/GridTable.h>
#include <string>
#include <vector>
#include <progress/Progress.h>
#include <Live.h>
#include "example_util.h"

using rich::progress::Progress;

// A one-row, two-cell grid table (Table.grid() + add_row) with renderable
// cells and no padding (Table.grid() defaults: box=None, padding=0,
// collapse_padding=True, pad_edge=False).
struct ProgressGrid {
    std::vector<rich::AnyRenderable> cells;
};

std::vector<rich::Segment> render_item(const ProgressGrid& g, const rich::Console& con,
                                       const rich::Options& opt) {
    std::vector<std::vector<std::optional<rich::AnyRenderable>>> rows;
    {
        std::vector<std::optional<rich::AnyRenderable>> row;
        row.reserve(g.cells.size());
        for (auto& c : g.cells) row.push_back(std::move(c));
        rows.push_back(std::move(row));
    }
    rich::grid_detail::GridOptions gopt;
    gopt.pad_top = gopt.pad_right = gopt.pad_bottom = gopt.pad_left = 0;
    gopt.collapse_padding = true;
    gopt.pad_edge = false;
    gopt.expand = false;
    return rich::grid_detail::render_grid_table(con, opt, rows, gopt);
}

std::pair<size_t, size_t> measure_item(const ProgressGrid& g, const rich::Console& con,
                                       const rich::Options& opt) {
    size_t w = 0;
    for (const auto& cell : g.cells)
        w = std::max(w, cell.measure(con, opt).second);
    return {w, w};
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    auto job_progress = std::make_shared<Progress>(std::vector<Progress::AnyColumn>{
        Progress::AnyColumn::of(std::make_shared<rich::progress::TextColumn>(
            rich::progress::TextColumn("{task.description}"))),
        Progress::AnyColumn::of(std::make_shared<rich::progress::SpinnerColumn>(
            rich::progress::SpinnerColumn())),
        Progress::AnyColumn::of(std::make_shared<rich::progress::BarColumn>(
            rich::progress::BarColumn())),
        Progress::AnyColumn::of(std::make_shared<rich::progress::TextColumn>(
            rich::progress::TextColumn(
                "[progress.percentage]{task.percentage:>3.0f}%")))});
    const auto job1 =
        job_progress->add_task("[green]Cooking", 100.0, 0.0, true, true,
                               job_progress->now());
    const auto job2 =
        job_progress->add_task("[magenta]Baking", 200.0, 0.0, true, true,
                               job_progress->now());
    const auto job3 =
        job_progress->add_task("[cyan]Mixing", 400.0, 0.0, true, true,
                               job_progress->now());
    (void)job1; (void)job2; (void)job3;

    double total = 0.0;
    for (const auto& task : job_progress->tasks())
        total += task.total.value_or(0.0);

    auto overall_progress = std::make_shared<Progress>();
    const auto overall_task =
        overall_progress->add_task("All Jobs", total, 0.0, true, true,
                                   overall_progress->now());

    // Panel.fit(overall, title=..., border_style="green", padding=(2, 2)) —
    // (lr, tb) in Python; C++ Padding takes (tb, lr).
    auto overall_panel = rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::decorator::Padding(
            rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                overall_progress}),
            2, 2)),
        rich::panel::PanelOptions{.title = "Overall Progress",
                                  .border_style = "green", .expand = false}));
    auto jobs_panel = rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::decorator::Padding(
            rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                job_progress}),
            2, 1)),
        rich::panel::PanelOptions{.title = "[b]Jobs", .border_style = "red",
                                  .expand = false}));

    ProgressGrid grid{std::vector<rich::AnyRenderable>{overall_panel, jobs_panel}};

    rich::live::Live live(rich::AnyRenderable(grid), 10.0);
    live.start();
    while (!overall_progress->finished()) {
        rich_examples::sleep_s(0.1, args);
        for (const auto& task : job_progress->tasks())
            if (!task.finished())
                job_progress->advance(task.id, 1.0, job_progress->now());
        double completed = 0.0;
        for (const auto& task : job_progress->tasks()) completed += task.completed;
        rich::progress::Progress::Update u;
        u.completed = completed;
        overall_progress->update(overall_task, u, overall_progress->now());
    }
    live.stop();
    return 0;
}
