# rich::traceback — traceback/traceback.h

- `struct Frame { address, module, symbol }` — one native stack frame.
- `capture_stack(max_frames = 32, skip = 0)` → `std::vector<Frame>` — collect the current stack (skip the capture frames themselves).
- `print_current_trace()` — print the current trace directly.

`Frame::module`/`symbol` are resolved where the platform allows; see [Tracebacks](../traceback.md) for the panel-rendering pattern.
