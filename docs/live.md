# Live Display

`rich::core::live::Live` renders a renderable *in place*, refreshing it as your data changes — the basis for progress displays and other dynamic output.

```cpp
#include <live.h>

rich::progress::ProgressTracker tracker;
int task = tracker.add_task({.description = "Working", .total = 100});

rich::live::Live live(rich::AnyRenderable(tracker), /*refresh_per_second=*/10);
live.start();
for (int i = 0; i < 10; ++i) {
    tracker.tick(task, 10);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}
live.stop();
```

![Status](imgs/status.gif)

## How it works

- `start()` switches the console into live mode (the console coordinates with any active status spinner); `stop()` leaves the final frame printed below prior output.
- The display refreshes at most `refresh_per_second` times per second.
- `update(renderable, refresh)` swaps the displayed renderable at any point.

## Notes

- Live output is not recorded by `export_text`/`save_*` exports, which leave the last frame only — matching Python's behavior for animated content.
- Anything printed while live is active appears *above* the live region, like Python's console logging during progress.
