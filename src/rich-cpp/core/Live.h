#pragma once
// rich::live — in-place terminal refresh engine (port of Python Rich's `rich.live.Live`).
//
// Real-TTY byte parity (live.py / live_render.py / control.py):
//   start (interactive):
//     [screen: \x1b[?1049h\x1b[H (Control.alt_screen(True))]
//     \x1b[?25l (show_cursor(False))
//     [auto_refresh: background thread calling refresh() at the rate]
//   refresh (interactive) — Python console.print(Control()) through the
//     render hook, which prepends LiveRender.position_cursor() (or
//     Control.home() on the alt screen) and appends the LiveRender frame:
//     [shape known, no screen: \r\x1b[2K + (h-1) x (\x1b[1A\x1b[2K)]
//     [screen: \x1b[H]
//     <frame: lines joined with \n, NO trailing newline — LiveRender
//     loop_last; screen mode wraps the frame in Screen (render_lines at
//     (W,H) + Segment.set_shape pads the block to W x H)>
//   stop (interactive):
//     [!screen: final refresh with vertical_overflow forced to "visible"]
//     [!screen && height > 0: \n (console.line())]
//     \x1b[?25h (show_cursor(True))
//     [screen: \x1b[?1049l (set_alt_screen(False))]
//     [transient && !screen && shape known: \r + h x (\x1b[1A\x1b[2K)
//     (LiveRender.restore_cursor())]
//
// Non-interactive (file / dumb terminal): start() and refresh() emit
// nothing (Python is_interactive is False; the refresh() pre-start
// exception — `not started and not transient` — renders the frame plainly);
// stop() renders the final frame plainly (no trailing newline) unless
// transient (screen forces transient -> nothing).
//
// Thread safety: update_renderable() swaps the stored renderable under a mutex;
// the refresh loop renders under the same lock and writes the whole frame
// atomically (single flush), so user threads can update from anywhere.

#include <rich_core.h>
#include <unicode/Unicode.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <ostream>
#include <thread>
#include <vector>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  define NOMINMAX
#  include <windows.h>
#  include <io.h>
#else
#  include <unistd.h>
#  include <sys/ioctl.h>
#endif

namespace rich::live {

namespace detail {

inline bool stream_is_tty(std::ostream& os) {
    int fd = -1;
#ifdef _WIN32
    if (&os == &std::cout) fd = _fileno(stdout);
    else if (&os == &std::cerr) fd = _fileno(stderr);
#else
    if (&os == &std::cout || &os == &std::clog) fd = 1;
    else if (&os == &std::cerr) fd = 2;
#endif
    if (fd < 0) return false;
#ifdef _WIN32
    return _isatty(fd) != 0;
#else
    return ::isatty(fd) != 0;
#endif
}

// Split rendered segments into visual lines (each without its trailing '\n').
inline std::vector<std::vector<rich::Segment>> segments_to_lines(std::vector<rich::Segment> segs) {
    std::vector<std::vector<rich::Segment>> lines;
    lines.emplace_back();
    for (auto& s : segs) {
        size_t start = 0;
        while (start < s.text.size()) {
            size_t nl = s.text.find('\n', start);
            if (nl == std::string::npos) {
                lines.back().push_back({s.text.substr(start), s.style});
                break;
            }
            lines.back().push_back({s.text.substr(start, nl - start), s.style});
            lines.emplace_back();
            start = nl + 1;
        }
    }
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

} // namespace detail

class Live {
public:
    // renderable: what to show; refresh_per_second: redraw rate (Python default 4.0);
    // transient: if true, erase the live region on stop (screen forces transient);
    // screen: alternate-screen mode;
    // vertical_overflow: "crop" | "ellipsis" | "visible" (Python default "ellipsis";
    //   forced to "visible" for the final stop frame, matching Live.stop());
    // auto_refresh: Python auto_refresh (default True); false = start()
    //   renders one frame synchronously and further frames come from
    //   explicit refresh() calls (deterministic for tests/oracles);
    // force_interactive: bypass stream_is_tty (oracle hook — Python reaches
    //   the interactive path via force_terminal on a forced console);
    // height: console height for vertical-overflow decisions (0 = auto 25);
    // console_opts: extra console options for the internal render console
    //   (color_system / force_terminal / no_color — needed so frame SGR
    //   matches a forced Python console).
    explicit Live(rich::AnyRenderable renderable,
                  double refresh_per_second = 4.0,
                  bool transient = false,
                  std::ostream& os = std::cout,
                  size_t width = 0,
                  bool screen = false,
                  const char* vertical_overflow = "ellipsis",
                  bool auto_refresh = true,
                  bool force_interactive = false,
                  size_t height = 0,
                  ConsoleOptions console_opts = {})
        : renderable_(std::move(renderable)),
          refresh_per_second_(refresh_per_second > 0 ? refresh_per_second : 4.0),
          transient_(transient || screen),
          screen_(screen),
          vertical_overflow_(vertical_overflow ? vertical_overflow : "ellipsis"),
          auto_refresh_(auto_refresh),
          os_(os),
          console_(width > 0 || height > 0 ||
                       console_opts.color_system.has_value() ||
                       console_opts.force_terminal.has_value() ||
                       console_opts.no_color.has_value()
                   ? &owned_console_
                   : &default_console_),
          owned_console_(os, merged_console_opts(width, height, std::move(console_opts))),
          default_console_(os),
          interactive_(force_interactive || detail::stream_is_tty(os)) {}

    static ConsoleOptions merged_console_opts(size_t width, size_t height,
                                              ConsoleOptions o) {
        ConsoleOptions m{.width = width, .height = height};
        if (o.color_system.has_value()) m.color_system = o.color_system;
        if (o.force_terminal.has_value()) m.force_terminal = o.force_terminal;
        if (o.no_color.has_value()) m.no_color = o.no_color;
        if (o.legacy_windows) m.legacy_windows = true;
        if (o.ascii_only) m.ascii_only = true;
        if (o.record) m.record = true;
        return m;
    }

    ~Live() { stop(); }

    Live(const Live&) = delete;
    Live& operator=(Live&) = delete;

    // Python Live.update(renderable, refresh=False): thread-safe swap of the
    // displayed renderable; refresh=true also redraws immediately.
    void update_renderable(rich::AnyRenderable r, bool redraw = false) {
        {
            std::lock_guard<std::mutex> lk(mu_);
            renderable_ = std::move(r);
        }
        if (redraw) refresh();
    }

    // Begin the live display. Interactive: alt-screen codes (screen mode),
    // hide cursor, start the refresh thread (auto_refresh). Non-interactive:
    // nothing (Python emits no bytes until stop).
    void start() {
        std::lock_guard<std::mutex> lk(mu_);
        if (started_) return;
        started_ = true;

        if (!interactive_) return;

        if (screen_) {
            // Python: set_alt_screen(True) -> Control.alt_screen(True) =
            // ENABLE_ALT_SCREEN + HOME.
            os_ << "\x1b[?1049h\x1b[H";
            os_.flush();
            alt_screen_ = true;
        }
        // Python: console.show_cursor(False) -> HIDE_CURSOR.
        os_ << "\x1b[?25l";
        os_.flush();

        if (auto_refresh_) {
            worker_ = std::jthread([this](std::stop_token st) {
                const auto period = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::duration<double>(1.0 / refresh_per_second_));
                const auto ns =
                    period.count() <= 0 ? std::chrono::nanoseconds{250000000} : period;
                while (!st.stop_requested()) {
                    // Spin on the steady clock: this Windows VM's Sleep()
                    // intermittently never wakes the thread (see
                    // example_util.h::sleep_s).
                    const auto end = std::chrono::steady_clock::now() + ns;
                    while (std::chrono::steady_clock::now() < end)
                        if (st.stop_requested()) break;
                    if (st.stop_requested()) break;
                    refresh();
                }
            });
        } else {
            // Python start(): if not auto_refresh: self.refresh()
            refresh_interactive_locked();
        }
    }

    // Python Live.refresh(): interactive -> print(Control()) through the
    // render hook (position_cursor/reset + LiveRender frame); non-interactive
    // before start (and not transient) -> the final frame, plainly.
    void refresh() {
        std::lock_guard<std::mutex> lk(mu_);
        if (interactive_) {
            refresh_interactive_locked();
        } else if (!started_ && !transient_) {
            render_plain_locked();
        }
    }

    // Stop. Interactive: final visible-overflow frame (no screen), console.line(),
    // show cursor, leave alt screen, restore_cursor (transient, no screen).
    // Non-interactive: final plain frame unless transient.
    void stop() {
        std::lock_guard<std::mutex> lk(mu_);
        if (!started_) return;
        started_ = false;

        if (!interactive_) {
            if (!transient_) render_plain_locked();
            return;
        }

        if (worker_.joinable()) {
            worker_.request_stop();
            worker_.join();
        }

        // Python: self.vertical_overflow = "visible"; refresh() — skipped on
        // the alt screen (the final frame would be drawn to the wrong buffer).
        if (!alt_screen_) {
            const char* saved = vertical_overflow_;
            vertical_overflow_ = "visible";
            refresh_interactive_locked();
            vertical_overflow_ = saved;
        }

        std::string buf;
        // Python: if not alt_screen and is_terminal and last_render_height:
        // console.line()
        if (!alt_screen_ && shape_h_ > 0) buf += "\n";
        // Python: console.show_cursor(True)
        buf += "\x1b[?25h";
        // Python: if alt_screen: set_alt_screen(False)
        if (alt_screen_) buf += "\x1b[?1049l";
        // Python: if transient and not alt_screen: control(restore_cursor())
        if (transient_ && !alt_screen_ && shape_h_ > 0) {
            buf += "\r";
            for (size_t i = 0; i < shape_h_; ++i) buf += "\x1b[1A\x1b[2K";
        }
        os_ << buf;
        os_.flush();
        if (alt_screen_) alt_screen_ = false;
    }

    bool started() const {
        std::lock_guard<std::mutex> lk(mu_);
        return started_;
    }

    // Vertical overflow handling (port of LiveRender.__rich_console__):
    //   "crop"     -> keep the first `height` lines;
    //   "ellipsis" -> keep the first `height - 1` lines and append one centered
    //                 "..." line (Text("...", justify="center") at `width`,
    //                 style live.ellipsis when `ellipsis_style` is given);
    //   "visible"  -> unchanged.
    // Lines carry no trailing newlines. Exposed so callers (and the oracle)
    // can drive the same logic LiveRender uses.
    static std::vector<std::vector<rich::Segment>> apply_vertical_overflow(
        std::vector<std::vector<rich::Segment>> lines, size_t height,
        const char* method, size_t width = 80,
        const rich::Style* ellipsis_style = nullptr) {
        if (method && height > 0 && lines.size() > height) {
            if (std::strcmp(method, "crop") == 0) {
                lines.resize(height);
            } else if (std::strcmp(method, "ellipsis") == 0) {
                lines.resize(height > 0 ? height - 1 : 0);
                size_t text_width = std::min<size_t>(width, 3);
                size_t lead = (width - text_width) / 2;
                size_t trail = width - text_width - lead;
                std::string line(text_width, ' ');
                for (size_t i = 0; i < text_width; ++i) line[i] = '.';
                std::string padded(lead, ' ');
                padded += line;
                padded.append(trail, ' ');
                lines.push_back({{padded,
                                  ellipsis_style ? *ellipsis_style : rich::Style{}}});
            }
            // "visible" (or unknown): unchanged
        }
        return lines;
    }

private:
    // Render the current renderable to lines at the console width. Caller holds mu_.
    std::vector<std::vector<rich::Segment>> current_lines_locked() const {
        Options opt{.width = tty_width()};
        auto segs = renderable_.render(*console_, opt);
        return detail::segments_to_lines(std::move(segs));
    }

    size_t tty_width() const {
        // Console::width() returns the configured width (0 = auto-detect); fall
        // back to terminal detection for interactive use.
        size_t w = console_->width();
        if (w == 0) {
#ifdef _WIN32
            CONSOLE_SCREEN_BUFFER_INFO csbi;
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            if (hOut != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(hOut, &csbi)) {
                int cw = csbi.srWindow.Right - csbi.srWindow.Left + 1;
                if (cw > 0) return static_cast<size_t>(cw);
            }
#else
            struct winsize ws;
            if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) return static_cast<size_t>(ws.ws_col);
#endif
        }
        return w > 0 ? w : 80;
    }

    // Plain text render (no ANSI, no control codes) used for non-interactive
    // streams. Mirrors Python's final frame (stop-time refresh on file/dumb):
    // the LiveRender lines joined by "\n" with NO trailing newline, vertical
    // overflow applied at the console height.
    void render_plain_locked() {
        auto lines = apply_vertical_overflow(current_lines_locked(), console_height(),
                                             vertical_overflow_, tty_width());
        for (size_t i = 0; i < lines.size(); ++i) {
            for (const auto& s : lines[i]) os_ << s.text;
            if (i + 1 < lines.size()) os_ << '\n';
        }
        os_.flush();
    }

    // Encode one frame line's segments with SGR per the console's active color
    // system (same logic as Console::emit_segments; links are not ported to
    // the live frame).
    std::string encode_line(const std::vector<rich::Segment>& line) const {
        const auto cs = console_->active_color_system();
        const bool strip = cs.has_value() && console_->no_color();
        std::string out;
        for (const auto& s : line) {
            if (cs.has_value()) {
                const std::string sgr =
                    style_sgr(s.style, *cs, strip);
                if (!sgr.empty()) out += sgr;
                out += s.text;
                if (!sgr.empty()) out += "\x1b[0m";
            } else {
                out += s.text;
            }
        }
        return out;
    }

    // One interactive refresh: cursor reset (position_cursor / Control.home) +
    // the frame (lines joined with "\n", no trailing newline). Caller holds mu_.
    // Vertical overflow is applied at the console height (Python applies it in
    // LiveRender.__rich_console__ against options.size.height); screen mode
    // additionally pads the frame to (W, H) — the Screen renderable.
    void refresh_interactive_locked() {
        const Style ellipsis = console_->get_style("live.ellipsis", "");
        auto lines = apply_vertical_overflow(
            current_lines_locked(), console_height(), vertical_overflow_,
            tty_width(), &ellipsis);
        if (lines.empty()) lines.push_back({});

        if (screen_) {
            // Python Screen.__rich_console__: render_lines at (W, H) then
            // Segment.set_shape(lines, W, H) — pad every line to W and add
            // blank lines up to H (all None-style).
            const size_t W = tty_width();
            const size_t H = console_height();
            for (auto& line : lines) {
                size_t w = 0;
                for (const auto& s : line) w += unicode::string_cell_len(s.text);
                if (w < W) line.push_back({std::string(W - w, ' '), rich::detail::kNoneStyle()});
            }
            while (lines.size() < H)
                lines.push_back({{std::string(W, ' '), rich::detail::kNoneStyle()}});
        }

        std::string buf;
        if (screen_) {
            // Python: reset = Control.home() if self._alt_screen else position_cursor()
            buf += "\x1b[H";
        } else if (shape_h_ > 0) {
            // Python LiveRender.position_cursor:
            // CARRIAGE_RETURN, ERASE_IN_LINE(2), (height-1) x (CURSOR_UP(1), ERASE_IN_LINE(2))
            buf += "\r\x1b[2K";
            for (size_t i = 1; i < shape_h_; ++i) buf += "\x1b[1A\x1b[2K";
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            if (i) buf += "\n";  // LiveRender loop_last: no trailing newline
            buf += encode_line(lines[i]);
        }
        os_ << buf;
        os_.flush();

        shape_h_ = lines.size();
        shape_w_ = 0;
        for (const auto& line : lines) {
            size_t w = 0;
            for (const auto& s : line) w += unicode::string_cell_len(s.text);
            shape_w_ = std::max(shape_w_, w);
        }
    }

    // Console height for overflow decisions (Python: options.size.height;
    // Console.size.height falls back to 25 when unset/non-terminal).
    size_t console_height() const {
        size_t h = console_->height();
        return h > 0 ? h : 25;
    }

    rich::AnyRenderable renderable_;
    double refresh_per_second_;
    bool transient_;
    bool screen_{false};
    const char* vertical_overflow_{"ellipsis"};
    bool auto_refresh_{true};
    std::ostream& os_;
    bool interactive_{false};

    mutable std::mutex mu_;
    bool started_{false};
    std::jthread worker_;
    size_t shape_w_{0};  // last rendered frame width (Segment.get_shape)
    size_t shape_h_{0};  // last rendered frame height (0 = nothing rendered yet)
    bool alt_screen_{false};

    // Console used only for width/render context (never writes through it).
    Console owned_console_;   // used when an explicit width/height was given
    Console default_console_; // used otherwise (width 0 = auto-detect)
    Console* console_{nullptr};
};

} // namespace rich::live
