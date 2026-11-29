# Progress

Rich can display progress for long-running operations: task totals, percentage, speed and elapsed time.

## The Progress renderable

`rich::progress::Progress` mirrors Python's `rich.progress.Progress`: add tasks, update them, and the renderable draws bars with the configured columns:

```cpp
#include <progress_bar.h>
#include <progress_tracker.h>
#include <live.h>

rich::progress::ProgressTracker tracker;
int task = tracker.add_task({.description = "Downloading", .total = 100});

rich::live::Live live(rich::AnyRenderable(tracker), /*refresh_per_second=*/10);
live.start();
for (int i = 0; i < 10; ++i)
    tracker.tick(task, 10);   // advance 10 units per step
live.stop();
```

![Progress](imgs/progress.png)

`ProgressTracker` tracks tasks without drawing; wrapping it in a [Live](live.md) makes it animate in place. `Progress` combines both (it is the Python-style facade with `add_task` / `start_task` / `stop_task` / `update` / `advance`).

## Task fields

Tasks carry `description`, an optional `total` (nullopt = indeterminate, pulsing bar), `completed`, visibility, and timing fields (`start_time`, `stop_time`, `finished_time`, `finished_speed`) with rolling speed samples.

- `tick(id, delta)` — advance a task.
- `update(id, Update{...})` — set total/completed/visibility in one call.
- `stop_task(id)` — freeze a task (marks its finish time).

## Counting loop iterations

The `track` adapter advances a task once per element:

```cpp
int sum = 0;
for (auto &x : rich::progress::track(tracker, "Summing")(items))
    sum += x;
```

## Simple bars

For a static (non-live) bar, `rich::ProgressBar` renders a bar at its current value:

```cpp
rich::ProgressBar bar(100, 28);
bar.update(85);
console.print(rich::AnyRenderable(bar));
```
