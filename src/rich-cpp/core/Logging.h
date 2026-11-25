#pragma once
// Port of Python rich.logging.RichHandler (15.0.0).
//
//   RichHandler — renders a log record through the console's log renderer
//                 (Console.log with the LogRender options): time column
//                 (strftime time_format, repeated times blanked), level
//                 column (level name ljust(8), themed logging.level.<name>
//                 over log.level), message (markup-parsed, ReprHighlighter,
//                 HTTP-verb keywords highlighted logging.keyword), path:line
//                 column.
//   LogRecord   — C++ stand-in for Python's logging.LogRecord: the caller
//                 fills in name/level/msg/lineno/pathname/created (Python's
//                 record is built by the logging machinery, which C++ has
//                 no equivalent of).
//
// Divergences (documented):
//   - Python's `self.format(record)` (a configurable logging.Formatter) has
//     no C++ equivalent — LogRecord.msg is already the formatted message.
//   - rich_tracebacks / tracebacks_*: Python renders Python tracebacks from
//     record.exc_info; C++ has no Python frames — pass a pre-built
//     traceback renderable via LogRecord.traceback instead (rendered below
//     the message in the message column, as in Python).
//   - The path column is not link-styled (Python styles it `link file://`);
//     the C++ log renderer renders plain path:line.

#include <rich_core.h>
#include <Text.h>
#include <Highlighter.h>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <string>
#include <vector>

namespace rich::logging {

// Python logging.LogRecord (the fields RichHandler consumes).
struct LogRecord {
    std::string name;       // logger name (record.name)
    std::string levelname;  // "DEBUG"/"INFO"/... (record.levelname)
    std::string msg;        // formatted message (self.format(record))
    int lineno{0};          // record.lineno
    std::string pathname;   // record.pathname (absolute source path)
    double created{0.0};    // record.created (time.time() seconds)
    // record.__dict__.get("markup", handler.markup)
    std::optional<bool> markup;
    // Optional pre-built traceback renderable rendered below the message
    // (Python: rich_tracebacks + record.exc_info).
    std::optional<AnyRenderable> traceback;
};

// Python RichHandler.__init__ kwargs (15.0.0 defaults).
struct RichHandlerOptions {
    bool show_time{true};
    bool omit_repeated_times{true};
    bool show_level{true};
    bool show_path{true};
    bool enable_link_path{true};  // accepted; see divergence note
    bool markup{false};
    std::string time_format{"[%x %X]"};  // Python LogRender default
    int level_width{8};                  // get_level_text ljust(8)
    std::vector<std::string> keywords{  // Python RichHandler.KEYWORDS
        "GET", "POST", "HEAD", "PUT", "DELETE", "OPTIONS", "TRACE", "PATCH",
    };
};

// Python rich.logging.RichHandler.
class RichHandler {
public:
    explicit RichHandler(Console& console, RichHandlerOptions opts = {})
        : console_(console), opts_(std::move(opts)) {}

    // Python RichHandler.emit: render the record and print it.
    void emit(const LogRecord& record) {
        const auto message = render_message(record);
        const std::string mstr = message.markup();
        LogOptions lo;
        lo.show_time = opts_.show_time;
        lo.omit_repeated_times = opts_.omit_repeated_times;
        lo.show_level = opts_.show_level;
        lo.show_path = opts_.show_path && !basename(record.pathname).empty();
        lo.time_format = opts_.time_format;
        lo.level_width = opts_.level_width;
        lo.level = record.levelname;
        std::string lower = record.levelname;
        for (auto& c : lower)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        lo.level_style = "logging.level." + lower;
        lo.path = basename(record.pathname);
        lo.line_no = record.lineno;
        if (record.created > 0.0) {
            const std::time_t t = static_cast<std::time_t>(record.created);
            std::tm tm_now{};
#ifdef _WIN32
            localtime_s(&tm_now, &t);
#else
            localtime_r(&t, &tm_now);
#endif
            lo.time = tm_now;
        }
        if (record.traceback.has_value()) lo.locals = *record.traceback;
        // The highlighted message is serialized back to markup (span styles
        // are named or definition words), so Console.log's markup parser
        // reproduces the exact Text.
        console_.log({std::string_view(mstr)}, lo);
    }

private:
    // Python RichHandler.render_message: from_markup when the record (or the
    // handler) enables markup, ReprHighlighter, then keyword highlighting.
    text::Text render_message(const LogRecord& record) const {
        const bool use_markup =
            record.markup.has_value() ? *record.markup : opts_.markup;
        text::Text message_text =
            use_markup ? text::Text::from_markup(record.msg)
                       : text::Text(record.msg);
        ReprHighlighter highlighter;
        message_text = highlighter(message_text);
        if (!opts_.keywords.empty())
            message_text.highlight_words(opts_.keywords, "logging.keyword");
        return message_text;
    }

    static std::string basename(const std::string& pathname) {
        const auto p = pathname.find_last_of("/\\");
        return p == std::string::npos ? pathname : pathname.substr(p + 1);
    }

    Console& console_;
    RichHandlerOptions opts_;
};

}  // namespace rich::logging
