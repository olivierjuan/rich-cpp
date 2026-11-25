// Counterpart of rich/examples/dynamic_progress.py — a dynamic group of
// progress bars showing multi-level progress for multiple tasks, each
// consisting of multiple steps.
// Divergence: {task.fields[action]} / {task.fields[name]} are not supported
// by the C++ TextColumn formatter; the fields are stored in the task
// description instead.
#include <rich_core.h>
#include <panel/Panel.h>
#include <array>
#include <string>
#include <vector>
#include <progress/Progress.h>
#include <Live.h>
#include "example_util.h"

using rich::progress::Progress;
using rich::progress::TaskId;
using rich::progress::TextColumn;
using AnyColumn = rich::progress::Progress::AnyColumn;

static const char* const step_actions[] = {"downloading", "configuring",
                                           "building", "installing"};

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    // Progress objects are owned by shared_ptrs and shared through LiveRef
    // so the Live display sees in-place updates (Python's Live re-renders
    // the same objects; AnyRenderable would copy them).
    auto current_app_progress = std::make_shared<Progress>(
        std::vector<AnyColumn>{
            AnyColumn::of(std::make_shared<rich::progress::TimeElapsedColumn>(
                rich::progress::TimeElapsedColumn())),
            AnyColumn::of(std::make_shared<TextColumn>(
                TextColumn("{task.description}")))});
    current_app_progress->set_get_time(rich_examples::steady_s);

    // progress bars for single app steps (hidden when the step is done)
    auto step_progress = std::make_shared<Progress>(
        std::vector<AnyColumn>{
            AnyColumn::of(std::make_shared<TextColumn>(TextColumn("  "))),
            AnyColumn::of(std::make_shared<rich::progress::TimeElapsedColumn>(
                rich::progress::TimeElapsedColumn())),
            AnyColumn::of(std::make_shared<TextColumn>(
                TextColumn("[bold purple]{task.description}"))),
            AnyColumn::of(std::make_shared<rich::progress::SpinnerColumn>(
                rich::progress::SpinnerColumn("simpleDots")))});
    step_progress->set_get_time(rich_examples::steady_s);

    // progress bar for the current app (progress in steps)
    auto app_steps_progress = std::make_shared<Progress>(
        std::vector<AnyColumn>{
            AnyColumn::of(std::make_shared<TextColumn>(
                TextColumn(
                    "[bold blue]Progress for app {task.description}: "
                    "{task.percentage:.0f}%"))),
            AnyColumn::of(std::make_shared<rich::progress::BarColumn>(
                rich::progress::BarColumn())),
            AnyColumn::of(std::make_shared<TextColumn>(
                TextColumn("({task.completed} of {task.total} steps done)")))});
    app_steps_progress->set_get_time(rich_examples::steady_s);

    // overall progress bar
    auto overall_progress = std::make_shared<Progress>(
        std::vector<AnyColumn>{
            AnyColumn::of(std::make_shared<rich::progress::TimeElapsedColumn>(
                rich::progress::TimeElapsedColumn())),
            AnyColumn::of(std::make_shared<rich::progress::BarColumn>(
                rich::progress::BarColumn())),
            AnyColumn::of(std::make_shared<TextColumn>(
                TextColumn("{task.description}")))});
    overall_progress->set_get_time(rich_examples::steady_s);

    auto group = rich::AnyRenderable(rich::Group(std::vector<rich::AnyRenderable>{
        rich::AnyRenderable(rich::panel::Panel(
            rich::AnyRenderable(rich::Group(std::vector<rich::AnyRenderable>{
                rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                    current_app_progress}),
                rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                    step_progress}),
                rich::AnyRenderable(rich_examples::LiveRef<Progress>{
                    app_steps_progress})})))),
        rich::AnyRenderable(rich_examples::LiveRef<Progress>{
            overall_progress})}));

    const std::vector<std::pair<std::string, std::array<int, 4>>> apps = {
        {"one", {2, 1, 4, 2}}, {"two", {1, 3, 8, 4}}, {"three", {2, 1, 3, 2}}};

    const auto overall_task_id =
        overall_progress->add_task("", static_cast<double>(apps.size()),
                                   0.0, true, true, overall_progress->now());

    // run steps for a single app, updating the corresponding progress bars
    auto run_steps = [&](const std::string& name, const std::array<int, 4>& step_times,
                         const TaskId app_steps_task_id) {
        for (size_t idx = 0; idx < step_times.size(); ++idx) {
            // add progress bar for this step (elapsed time + spinner)
            const auto step_task_id = step_progress->add_task(
                step_actions[idx], 100.0, 0.0, true, true, step_progress->now());
            for (int tick = 0; tick < step_times[idx]; ++tick) {
                rich_examples::sleep_s(0.5, args);
                step_progress->advance(step_task_id, 1.0, step_progress->now());
            }
            // stop and hide the step bar when done
            step_progress->stop_task(step_task_id, step_progress->now());
            rich::progress::Progress::Update u;
            u.visible = false;
            step_progress->update(step_task_id, u, step_progress->now());
            // advance the app-level bar one step
            app_steps_progress->advance(app_steps_task_id, 1.0,
                                        app_steps_progress->now());
        }
    };

    rich::live::Live live(group);
    live.start();
    for (size_t idx = 0; idx < apps.size(); ++idx) {
        const auto& [name, step_times] = apps[idx];
        // update message on the overall progress bar
        rich::progress::Progress::Update u;
        u.description = "[bold #AAAAAA](" + std::to_string(idx) + " out of " +
                        std::to_string(apps.size()) + " apps installed)";
        overall_progress->update(overall_task_id, u, overall_progress->now());

        const auto current_task_id = current_app_progress->add_task(
            "Installing app " + name, 100.0, 0.0, true, true,
            current_app_progress->now());
        const auto app_steps_task_id = app_steps_progress->add_task(
            name, static_cast<double>(step_times.size()), 0.0, true, true,
            app_steps_progress->now());
        run_steps(name, step_times, app_steps_task_id);

        // hide the steps bar for this app
        rich::progress::Progress::Update hide;
        hide.visible = false;
        app_steps_progress->update(app_steps_task_id, hide,
                                   app_steps_progress->now());
        current_app_progress->stop_task(current_task_id,
                                        current_app_progress->now());
        rich::progress::Progress::Update done;
        done.description = "[bold green]App " + name + " installed!";
        current_app_progress->update(current_task_id, done,
                                     current_app_progress->now());

        // the app is done
        overall_progress->advance(overall_task_id, 1.0,
                                  overall_progress->now());
    }
    // final update for message on overall progress bar
    rich::progress::Progress::Update final;
    final.description = "[bold green]" + std::to_string(apps.size()) +
                        " apps installed, done!";
    overall_progress->update(overall_task_id, final, overall_progress->now());
    live.stop();
    return 0;
}
