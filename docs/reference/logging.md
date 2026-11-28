# rich::logging::RichHandler — core/logging.h

- `RichHandler(Console&, RichHandlerOptions = {})`; `emit(const LogRecord&)` renders the record through `Console::log`.
- `RichHandlerOptions`: `show_time{true}`, `omit_repeated_times{true}`, `show_level{true}`, `show_path{true}`, `enable_link_path{true}`, `markup{false}`, `time_format{"[%x %X]"}`, `level_width{8}`, `keywords` (HTTP methods).
- `LogRecord`: `name`, `levelname`, `msg`, `lineno`, `pathname`, `created`, `markup` (optional override), `traceback` (optional renderable).
