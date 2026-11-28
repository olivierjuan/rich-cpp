# rich::progress — progress/progress.h

## Progress

Python's `rich.progress.Progress` facade:

- `add_task(description, total, ...)` → `TaskId`; `start_task(id)` / `stop_task(id)`.
- `update(id, Update{completed, total, advance, visible, ...})`; `advance(id, delta)`.
- `Progress::Options` — columns configuration, speed display, expand.

## ProgressTracker — progress/progress_tracker.h

The headless tracker (pairs with [Live](live.md)):

- `add_task(TaskOptions{.description, .total})` → `TaskId`.
- `tick(id, delta)`; `tasks[id]` → `Task` with `description`, `total`, `completed`, `started()`, `finished()`, `finished_time`, `finished_speed`, `samples`.
- Printable via `AnyRenderable(tracker)`.

## track — progress/track.h

```cpp
for (auto &x : rich::progress::track(tracker, "Summing")(items))
    process(x);
```

Advances one task per element for the duration of the range-for.
