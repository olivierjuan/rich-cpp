# rich::live::Live — core/live.h

- `Live(AnyRenderable, refresh_per_second)` — construct with the displayed renderable.
- `start()` / `stop()` — enter/leave live mode (final frame stays printed).
- `update(AnyRenderable, refresh = false)` — swap the display, thread-safe.
- `console.set_live(live)` / `clear_live()` — the console coordinates printers with the active live region.

Live frames are not recorded in exports; prints during live appear above the region.
