# Logging Handler

Rich supplies a logging handler which will format and colorize text written by a logging framework.

There is no standard logging framework in C++, so `rich::logging::RichHandler` exposes the *render* step: build a `LogRecord` and hand it to `emit`, which renders the message through the console's [log grid](console.md) with timestamps, levels and path decorations.

```cpp
#include <logging.h>

rich::Console console;
rich::logging::RichHandler log_handler(console);

rich::logging::LogRecord record;
record.name = "rich";
record.levelname = "INFO";
record.msg = "Hello, World!";
record.created = /* time.time() equivalent */ 0.0;

log_handler.emit(record);
```

![Log](imgs/log.png)

## Handler options

`rich::logging::RichHandlerOptions` mirrors Python's `RichHandler(...)` keyword arguments:

- `show_time` (default true) and `time_format` (default `"[%x %X]"`).
- `show_level` (default true), `show_path` (default true), `enable_link_path`.
- `omit_repeated_times` (default true) — repeated timestamps are blanked.
- `markup` (default false) — render [console markup](markup.md) in the message.
- `level_width` (default 8) — column width for the level name.
- `keywords` — HTTP method words rendered specially (GET, POST, ...).

## Exceptions

If the record carries a `traceback` renderable (build one with [traceback](traceback.md) helpers), it is rendered below the message the way Python's handler shows `exc_info`.
