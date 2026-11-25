// Counterpart of rich/examples/jobs.py — a demonstration of progress with a
// current task and overall progress.
// Divergences:
//   - Progress(auto_refresh=False): the C++ Progress has no auto_refresh
//     option; refresh() is called manually after each log line, which
//     produces the same output sequence;
//   - progress.reset(task, ...) is emulated with stop_task + update +
//     start_task.
#include <rich_core.h>
#include <panel/Panel.h>
#include <string>
#include <vector>
#include <progress/Progress.h>
#include <panel/Padding.h>
#include "example_util.h"

static void reset_task(rich::progress::Progress& progress,
                       rich::progress::TaskId task, double total,
                       const std::string& description) {
    progress.stop_task(task, progress.now());
    rich::progress::Progress::Update u;
    u.total = total;
    u.description = description;
    progress.update(task, u, progress.now());
    progress.start_task(task, progress.now());
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    const std::vector<int> JOBS = {100, 150, 25, 70, 110, 90};

    rich::Console console;
    rich::progress::Progress progress;
    progress.set_console(&console);
    progress.set_get_time(rich_examples::steady_s);
    int total = 0;
    for (int job : JOBS) total += job;
    const auto master_task =
        progress.add_task("overall", static_cast<double>(total));
    const auto jobs_task = progress.add_task("jobs");

    console.print(rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::decorator::Padding(
            rich::AnyRenderable(rich::StyledText{
                "[bold blue]A demonstration of progress with a current task "
                "and overall progress."}),
            1, 1)),
        rich::panel::PanelOptions{})));

    progress.start();
    for (size_t job_no = 0; job_no < JOBS.size(); ++job_no) {
        const int job = JOBS[job_no];
        progress.log("Starting job #" + std::to_string(job_no));
        progress.refresh();
        rich_examples::sleep_s(0.2, args);
        reset_task(progress, jobs_task, static_cast<double>(job),
                   "job [bold yellow]#" + std::to_string(job_no));
        for (int i = 0; i < job; ++i) {
            // Python: for wait in progress.track(range(job), task_id=jobs_task)
            progress.advance(jobs_task, 1.0, progress.now());
            rich_examples::sleep_s(0.01, args);
        }
        progress.advance(master_task, static_cast<double>(job), progress.now());
        progress.log("Job #" + std::to_string(job_no) + " is complete");
        progress.refresh();
    }
    progress.log(rich::AnyRenderable(rich::panel::Panel(
        rich::AnyRenderable(rich::decorator::Padding(
            rich::AnyRenderable(rich::StyledText{":sparkle: All done! :sparkle:"}),
            1, 1)),
        rich::panel::PanelOptions{.border_style = "green"})));
    progress.stop();
    return 0;
}
