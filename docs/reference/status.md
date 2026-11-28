# rich::status — core/status.h

- `Status(std::string description)` + `start(Console&)` / `stop()` — spinner + message; `update(speed)` defers a speed change to the next frame (Python parity).
- `console.status(description, spinner = "dots", speed = 0.0)` → RAII `StatusContext` — the spinner clears at scope exit.

Spinner frame sets are defined in `core/spinner_table.h`; the spinner name selects the frame sequence.
