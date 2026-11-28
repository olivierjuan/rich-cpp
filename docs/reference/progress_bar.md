# rich::ProgressBar — core/progress_bar.h

- `ProgressBar(total, width)` — a static bar renderable.
- `update(amount)` / `advance(delta)` — set the completed value.
- Rendering honors `bar.finished` / `bar.complete` styles and the percentage/percentage-Complete columns.
