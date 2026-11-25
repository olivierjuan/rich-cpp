#pragma once
#include "rich_export.h"
#include "Errors.h"
#include "Palette.h"
#include "Repr.h"
#include "TerminalTheme.h"
#include <string_view>
#include <string>
#include <vector>
#include <type_traits>
#include <concepts>
#include <map>
#include <iosfwd>
#include <memory>
#include <iostream>
#include <sstream>
#include <utility>
#include <cstdint>
#include <algorithm>
#include <limits>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <optional>
#include <variant>

namespace rich {

struct RICH_EXPORT Color {
    // Mirrors Python rich.color.ColorType (0 = unset here; Python has no
    // "none", its constructor default is ColorType.DEFAULT). Windows =
    // ColorType.WINDOWS (legacy 16-color Windows palette; SGR codes are
    // identical to the standard 0-15 range).
    enum class Type { None, Standard, Rgb, Charcoal, Windows, Default };
    Type type{Type::None};
    uint8_t r{0};
    uint8_t g{0};
    uint8_t b{0};
    // Standard: SGR foreground code (30-37 / 90-97; background is ansi + 10).
    // Charcoal: 0-255 palette index (Python ColorType.EIGHT_BIT, `color(N)`).
    uint8_t ansi{0};

    static constexpr Color from_ansi(uint8_t code) {
        Color c;
        c.type = Type::Standard;
        c.ansi = code;
        return c;
    }
    static constexpr Color rgb(uint8_t red, uint8_t green, uint8_t blue) {
        Color c;
        c.type = Type::Rgb;
        c.r = red; c.g = green; c.b = blue;
        return c;
    }
    static constexpr Color charcoal(uint8_t index) {
        Color c;
        c.type = Type::Charcoal;
        c.ansi = index;
        return c;
    }
    // Python Color.default() (ColorType.DEFAULT -> SGR 39/49).
    static constexpr Color dflt() {
        Color c;
        c.type = Type::Default;
        return c;
    }
    // rich._palettes.EIGHT_BIT_PALETTE lookup (index 0-255 -> RGB):
    // 0-15 base colors, 16-231 the 6x6x6 cube (levels 0,95,135,175,215,255),
    // 232-255 the 24-step gray ramp (8..238 step 10).
    static void charcoal_rgb(int index, int& r, int& g, int& b);
    constexpr bool operator==(const Color&) const = default;

    // Python Color.name (15.0.0: the parse-input name, typically):
    // STANDARD/WINDOWS -> the 16 palette names by SGR code,
    // CHARCOAL -> "color(N)", RGB -> "rgb(r,g,b)", DEFAULT -> "default".
    std::string name() const {
        static const char* kNames[8] = {"black",   "red",       "green",
                                        "yellow",  "blue",      "magenta",
                                        "cyan",    "white"};
        if (type == Type::Charcoal)
            return "color(" + std::to_string(ansi) + ")";
        if (type == Type::Rgb)
            return "rgb(" + std::to_string(r) + "," + std::to_string(g) +
                   "," + std::to_string(b) + ")";
        if (type == Type::Default) return "default";
        if (type == Type::Standard || type == Type::Windows) {
            if (ansi >= 30 && ansi <= 37) return kNames[ansi - 30];
            if (ansi >= 90 && ansi <= 97)
                return std::string("bright_") + kNames[ansi - 90];
        }
        return "";
    }

    // Python ColorType name in repr: ColorType.STANDARD / EIGHT_BIT /
    // TRUECOLOR / WINDOWS / DEFAULT.
    std::string type_name() const {
        switch (type) {
        case Type::Standard: return "ColorType.STANDARD";
        case Type::Charcoal: return "ColorType.EIGHT_BIT";
        case Type::Rgb:      return "ColorType.TRUECOLOR";
        case Type::Windows:  return "ColorType.WINDOWS";
        case Type::Default:  return "ColorType.DEFAULT";
        default:             return "ColorType.DEFAULT";
        }
    }

    // Python Color.number: 0-15 palette index (STANDARD/WINDOWS), 0-255
    // (EIGHT_BIT), None otherwise.
    std::optional<int> number() const {
        if (type == Type::Charcoal) return static_cast<int>(ansi);
        if (type == Type::Standard || type == Type::Windows) {
            if (ansi >= 30 && ansi <= 37) return static_cast<int>(ansi - 30);
            if (ansi >= 90 && ansi <= 97) return static_cast<int>(ansi - 90);
        }
        return std::nullopt;
    }

    // Python repr(Color): Color('name', ColorType.X, number=N[,
    // triplet=ColorTriplet(red=R, green=G, blue=B)]).
    std::string repr() const {
        std::string s =
            "Color(" + repr::py_repr_string(name()) + ", " + type_name();
        if (const auto n = number())
            s += ", number=" + std::to_string(*n);
        if (type == Type::Rgb)
            s += ", triplet=ColorTriplet(red=" + std::to_string(r) +
                 ", green=" + std::to_string(g) + ", blue=" + std::to_string(b) +
                 ")";
        return s + ")";
    }
};

// Python rich.color.ColorSystem (IntEnum 1-4; 4 = the 16-color legacy
// Windows console palette, selected by Python on a no-VT Windows terminal).
enum class ColorSystem { Standard = 1, EightBit = 2, Truecolor = 3, Windows = 4 };

// Python console.COLOR_SYSTEMS — parse a color-system name. nullopt for an
// unknown name (Python: KeyError).
RICH_EXPORT std::optional<ColorSystem> parse_color_system(std::string_view name);

// Python Color.downgrade: convert a color to a system with fewer colors.
RICH_EXPORT Color downgrade_color(const Color& c, ColorSystem system);

// Python rich.color.parse_rgb_hex: six hex characters to a ColorTriplet
// (asserts length 6; bad digits throw the Python int() ValueError text).
RICH_EXPORT ColorTriplet parse_rgb_hex(const std::string& hex_color);

struct RICH_EXPORT Style {
    bool bold{false};
    bool dim{false};
    bool italic{false};
    bool underline{false};
    bool reverse{false};
    bool strike{false};
    // Extra SGR attributes (Python rich.style._style_map bits 4,5,7,9-12).
    bool blink{false};
    bool blink2{false};
    bool conceal{false};
    bool underline2{false};
    bool frame{false};
    bool encircle{false};
    bool overline{false};
    Color color;
    Color bg_color;
    // Python Style tracks which boolean attributes were *explicitly set* in
    // the constructor; repr emits them even when false (e.g.
    // Style(color='green', bold=False) -> "bold=False"). C++ internal bit
    // layout: 0=bold, 1=dim, 2=italic, 3=underline, 4=reverse, 5=strike,
    // 6=blink, 7=blink2, 8=conceal, 9=underline2, 10=frame, 11=encircle,
    // 12=overline. (SGR emission order follows Python, not this layout.)
    uint16_t explicit_bits{0};
    // Hyperlink target (Python Style.link); OSC 8 on terminal render.
    std::string link;
    uint32_t link_id{0};

    constexpr bool operator==(const Style& o) const {
        return bold == o.bold && dim == o.dim && italic == o.italic &&
               underline == o.underline && reverse == o.reverse &&
               strike == o.strike && blink == o.blink && blink2 == o.blink2 &&
               conceal == o.conceal && underline2 == o.underline2 &&
               frame == o.frame && encircle == o.encircle &&
               overline == o.overline && color == o.color &&
               bg_color == o.bg_color && explicit_bits == o.explicit_bits &&
               link == o.link;
    }

    // Python bool(Style): false only for the null style (no attributes,
    // colors, explicit bits, or link).
    bool truthy() const {
        return explicit_bits != 0 || bold || dim || italic || underline ||
               reverse || strike || blink || blink2 || conceal ||
               underline2 || frame || encircle || overline ||
               color.type != Color::Type::None ||
               bg_color.type != Color::Type::None || !link.empty();
    }

    // Python Style.__add__ / _add: right operand wins for the attribute bits
    // it explicitly set; colors/bg/link take `right or left`; explicit bits
    // union. A null (kNoneStyle) operand is the identity.
    Style operator+(const Style& o) const;

    // Python str(Style) (15.0.0): regenerate the style definition from the
    // explicit attributes — attribute words in Python order (bold, dim,
    // italic, underline, blink, blink2, reverse, conceal, strike,
    // underline2, frame, encircle, overline — only explicitly set bits),
    // then the color name, then "on <bgcolor>", then "link <link>";
    // "none" when nothing is set. Used by Text.markup round-tripping.
    std::string definition() const {
        std::string out;
        auto add = [&](bool flag, uint16_t bit, const char* on,
                       const char* off) {
            if (explicit_bits & bit) {
                if (!out.empty()) out.push_back(' ');
                out += flag ? on : off;
            }
        };
        add(bold, 0x0001, "bold", "not bold");
        add(dim, 0x0002, "dim", "not dim");
        add(italic, 0x0004, "italic", "not italic");
        add(underline, 0x0008, "underline", "not underline");
        add(blink, 0x0040, "blink", "not blink");
        add(blink2, 0x0080, "blink2", "not blink2");
        add(reverse, 0x0010, "reverse", "not reverse");
        add(conceal, 0x0100, "conceal", "not conceal");
        add(strike, 0x0020, "strike", "not strike");
        add(underline2, 0x0200, "underline2", "not underline2");
        add(frame, 0x0400, "frame", "not frame");
        add(encircle, 0x0800, "encircle", "not encircle");
        add(overline, 0x1000, "overline", "not overline");
        if (color.type != Color::Type::None) {
            const std::string cn = color.name();
            if (!cn.empty()) {
                if (!out.empty()) out.push_back(' ');
                out += cn;
            }
        }
        if (bg_color.type != Color::Type::None) {
            const std::string cn = bg_color.name();
            if (!cn.empty()) {
                if (!out.empty()) out.push_back(' ');
                out += "on " + cn;
            }
        }
        if (!link.empty()) {
            if (!out.empty()) out.push_back(' ');
            out += "link " + link;
        }
        return out.empty() ? "none" : out;
    }

    // Python repr(Style) (rich_repr auto_repr, not angular):
    // Style(color=Color(...), bgcolor=Color(...), bold=True, ..., link='...')
    // — color/bgcolor only when set; each boolean only when EXPLICITLY set
    // (its explicit bit is on), printed True/False; link when set. Meta is
    // omitted (C++ Style carries no meta). Order follows __rich_repr__.
    std::string repr() const {
        std::string s = "Style(";
        bool first = true;
        auto kv = [&s, &first](std::string_view k, std::string v) {
            if (!first) s += ", ";
            first = false;
            s += k;
            s += "=";
            s += std::move(v);
        };
        if (color.type != Color::Type::None) kv("color", color.repr());
        if (bg_color.type != Color::Type::None) kv("bgcolor", bg_color.repr());
        auto bkv = [&](bool flag, uint16_t bit, const char* k) {
            if (explicit_bits & bit) kv(k, flag ? "True" : "False");
        };
        bkv(bold, 0x0001, "bold");
        bkv(dim, 0x0002, "dim");
        bkv(italic, 0x0004, "italic");
        bkv(underline, 0x0008, "underline");
        bkv(blink, 0x0040, "blink");
        bkv(blink2, 0x0080, "blink2");
        bkv(reverse, 0x0010, "reverse");
        bkv(conceal, 0x0100, "conceal");
        bkv(strike, 0x0020, "strike");
        bkv(underline2, 0x0200, "underline2");
        bkv(frame, 0x0400, "frame");
        bkv(encircle, 0x0800, "encircle");
        if (!link.empty()) kv("link", repr::py_repr_string(link));
        return s + ")";
    }
};

struct RICH_EXPORT Segment {
    std::string text;
    Style style;

    // Python Segment is a dataclass (eq by text + style).
    bool operator==(const Segment& o) const {
        return text == o.text && style == o.style;
    }

    // Python repr(Segment): Segment('text') — the style arg is omitted for
    // the null style (Python style=None); C++ Segments carry no control.
    std::string repr() const {
        std::string s = "Segment(" + repr::py_repr_string(text);
        if (style.truthy()) s += ", " + style.repr();
        return s + ")";
    }
};

namespace detail {
// Sentinel for Python's style=None (plain strings without markup tags and the
// appended newline). Distinct from an explicit empty Style, which markup gap
// pieces carry and whose repr must appear in export_svg's unique_id hash.
RICH_EXPORT const Style& kNoneStyle();
} // namespace detail

// Python rich.style.NULL_STYLE: the shared Style.null() singleton.
inline const Style& NULL_STYLE() { return detail::kNoneStyle(); }

// Port of rich.segment.Segment.split_and_crop_lines(segments, length,
// pad=False, include_new_lines=True), flattened into one stream: every '\n'
// becomes a standalone style=None segment and each line is cropped to
// `length` cells at cell boundaries (no padding). Used by Console::print and
// the Progress live-frame emission.
RICH_EXPORT std::vector<Segment> split_and_crop_lines(std::vector<Segment>&&,
                                                      size_t);

// Python rich.segment.SegmentLines: a simple renderable wrapping a number of
// lines of segments (an intermediate in the rendering process).
// new_lines=true yields a newline after EACH line (including the last);
// new_lines=false yields the lines adjacent with no newlines at all
// (Python SegmentLines.__rich_console__).
struct RICH_EXPORT SegmentLines {
    std::vector<std::vector<Segment>> lines;
    bool new_lines{false};

    bool operator==(const SegmentLines& o) const {
        return new_lines == o.new_lines && lines == o.lines;
    }
};

// Python rich.text.OverflowMethod / ConsoleOptions.overflow (None → "fold").
enum class Overflow { Fold, Crop, Ellipsis };

struct Options {
    bool show_border{true};
    size_t width{80};
    size_t height{0}; // 0 = not applicable / auto
    // Overflow applied by text renderers that do not set their own
    // (Python: overflow = self.overflow or options.overflow or "fold").
    Overflow overflow{Overflow::Fold};
    bool no_wrap{false};
};

class Console;

// Python SegmentLines.__rich_console__ (see the struct above).
inline std::vector<Segment> render_item(const SegmentLines& sl, const Console&,
                                        const Options&) {
    std::vector<Segment> out;
    const Style none = detail::kNoneStyle();
    for (const auto& line : sl.lines) {
        for (const auto& s : line) out.push_back(s);
        if (sl.new_lines) out.push_back(Segment{"\n", none});
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const SegmentLines&, const Console&,
                                              const Options&) {
    // Pre-split lines: the print path renders directly; no measure needed
    // (Python: no __rich_measure__; the default measures via render).
    return {0, 0};
}

template<class T, class C, class Opt>
concept Renderable = requires(const T& t, const C& c, const Opt& o) {
    { render_item(t, c, o) } -> std::same_as<std::vector<Segment>>;
    { measure_item(t, c, o) } -> std::convertible_to<std::pair<size_t, size_t>>;
};

class RICH_EXPORT AnyRenderable {
public:
    AnyRenderable() = default;

    template<class T>
    requires Renderable<std::decay_t<T>, Console, Options>
    AnyRenderable(const T& t)
        : self_(std::make_shared<Model<std::decay_t<T>>>(t)) {}

    // Type-erased copy/move: copies the shared model (which owns a copy of T).
    // For non-copyable T this is only viable at wrap time; subsequent copies
    // of the AnyRenderable share the same Model instance via shared_ptr.
    AnyRenderable(const AnyRenderable&) = default;
    AnyRenderable& operator=(const AnyRenderable&) = default;
    AnyRenderable(AnyRenderable&&) noexcept = default;
    AnyRenderable& operator=(AnyRenderable&&) noexcept = default;

    std::vector<Segment> render(const Console& con, const Options& opt) const {
        return self_ ? self_->render(con, opt) : std::vector<Segment>{};
    }
    std::pair<size_t, size_t> measure(const Console& con, const Options& opt) const {
        return self_ ? self_->measure(con, opt) : std::pair<size_t, size_t>{0, 0};
    }

    bool empty() const noexcept { return !self_; }

    // Python Console.print path: Text renderables are collected through
    // Text(" ").join([t]) (Console._collect_renderables), and join builds
    // from the separator's blank_copy() — so the Text's base style,
    // justify, and overflow are dropped; only content and spans survive.
    // Other renderables pass through unchanged (default hook).
    std::vector<Segment> print_render(const Console& con, const Options& opt) const {
        return self_ ? self_->print_render(con, opt) : std::vector<Segment>{};
    }

public:
    struct Concept {
        virtual ~Concept() = default;
        virtual std::vector<Segment> render(const Console& con, const Options& opt) const = 0;
        virtual std::pair<size_t, size_t> measure(const Console& con, const Options& opt) const = 0;
        virtual std::vector<Segment> print_render(const Console& con, const Options& opt) const {
            return render(con, opt);
        }
    };

    template<class T>
    struct Model final : Concept {
        // Owns a copy of the wrapped value. Constructed once at wrap time;
        // AnyRenderable copies thereafter share this Model via shared_ptr.
        explicit Model(const T& t) : t_(t) {}

        std::vector<Segment> render(const Console& con, const Options& opt) const override {
            return render_item(t_, con, opt);
        }
        std::pair<size_t, size_t> measure(const Console& con, const Options& opt) const override {
            return measure_item(t_, con, opt);
        }

        T t_;
    };

private:
    std::shared_ptr<const Concept> self_;
};

// Python rich.console.NoChange / rich.protocol.NoChangeType: sentinel
// instance returned by rich_cast for non-renderable objects.
struct RICH_EXPORT NoChange {
    constexpr bool operator==(const NoChange&) const noexcept { return true; }
};
inline const NoChange NO_CHANGE{};

// Python rich.protocol.is_renderable (also rich.measure / rich.table):
// an object may be rendered by Rich. C++'s static duck-check: the type
// satisfies the Renderable concept (render_item/measure_item). The
// type-erased AnyRenderable is renderable by construction (Console has a
// dedicated print/measure path for it).
template <class T>
constexpr bool is_renderable(const T&) noexcept {
    using D = std::decay_t<T>;
    return std::is_same_v<D, AnyRenderable> || Renderable<D, Console, Options>;
}

// Python rich.protocol.rich_cast (also rich.console / rich.measure):
// cast an object to a renderable; returns NO_CHANGE (never throws) when
// the type is not renderable. Python's `__rich__` call-chain has no C++
// analog — C++ renderables implement the Renderable concept directly.
// Copying the wrapped value may throw, so no noexcept.
template <class T>
std::variant<AnyRenderable, NoChange> rich_cast(const T& t) {
    if (!is_renderable(t)) return NO_CHANGE;
    return AnyRenderable(t);
}

// Python Style._make_ansi_codes order: bold, dim, italic, underline, blink,
// blink2, reverse, conceal, strike, underline2, frame, encircle, overline —
// only attributes that are set AND explicitly set (Python
// `_attributes & _set_attributes`) — then color, then background (each
// downgraded to `system`). `strip_color` mirrors Segment.remove_color
// (NO_COLOR mode): colors dropped, attributes kept. Empty string = nothing.
RICH_EXPORT std::string style_sgr(const Style& s, ColorSystem system,
                                  bool strip_color = false);
// Python Style.parse: a full style definition — space-separated words
// (attribute words + aliases, colors, `on <color>` backgrounds). An
// unrecognized word throws rich::StyleSyntaxError (Python Style.parse).
RICH_EXPORT Style parse_style_def(std::string_view definition);

struct ConsoleOptions {
    size_t width{80};
    size_t height{0}; // 0 = auto-detect (defaults to 25 rows)
    bool record{false};
    // Python Console(legacy_windows: Optional[bool] = None): nullopt =
    // auto-detect (rich.console.detect_legacy_windows — Windows only; a
    // non-VT console, incl. a piped stdout, is "legacy"); explicit
    // true/false always wins.
    std::optional<bool> legacy_windows;
    // Python Console(ascii_only=...): force ASCII glyphs (box substitution,
    // progress bar "-" model).
    bool ascii_only{false};
    // Python Console(safe_box=...): substitute boxes that don't render on
    // legacy Windows raster fonts (see box::box_substitute).
    bool safe_box{true};
    // Python Console(force_terminal=...): nullopt = auto-detect TTY,
    // true = force styled output, false = force plain.
    std::optional<bool> force_terminal;
    // Python Console(color_system=...): nullopt = auto-detect (a non-TTY
    // stream renders plain text, like Python).
    std::optional<ColorSystem> color_system;
    // Python Console(no_color=...): nullopt = NO_COLOR env var.
    std::optional<bool> no_color;
};

// Python Console.log options. Python resolves time from get_datetime()
// (injectable) and the caller's file/line from the stack; C++ has no
// portable stack walk, so path/line_no are explicit.
struct LogOptions {
    bool show_time{true};
    bool show_path{false};
    std::string path;  // e.g. "main.cpp" (rendered with style log.path: dim)
    int line_no{0};    // appended as ":42"
    std::optional<std::tm> time;  // nullopt = current local time
    bool omit_repeated_times{true};  // same formatted time -> blanked column
    // Python LogRender time_format: strftime format for the time cell
    // (Console.log default "[%H:%M:%S]"; rich.logging.RichHandler uses
    // "[%x %X]").
    std::string time_format{"[%H:%M:%S]"};
    // Python LogRender show_level / get_level_text: the level column,
    // level name ljust(level_width) styled level_style (resolved via the
    // theme) over the column style log.level.
    bool show_level{false};
    std::string level;        // e.g. "INFO"
    std::string level_style;  // e.g. "logging.level.info" (theme name)
    int level_width{8};
    // Python log(log_locals=True): render_scope(locals, title="[i]locals") is
    // appended after the message renderables in the message column. C++ has
    // no stack walk — the caller supplies the locals renderable (e.g.
    // rich::render_scope(...)); empty = no locals.
    AnyRenderable locals;
};

// Port of rich.default_styles.DEFAULT_STYLES (style names referenced by
// Console.log, Rule, Table, Panel, ...).
RICH_EXPORT const std::map<std::string, Style>& default_styles();

// Python rich.theme.Theme: a name -> Style mapping. `inherit=true` (default)
// seeds the map from DEFAULT_STYLES (port of rich.default_styles) before
// applying user definitions.
class RICH_EXPORT Theme {
public:
    Theme() : styles_(default_styles()) {}
    explicit Theme(bool inherit) : styles_(inherit ? default_styles() : std::map<std::string, Style>{}) {}
    // String definitions are parsed like style definitions (words such as
    // "bold red", "rgb(249,38,114)", "on blue"); an unparseable definition
    // throws rich::StyleSyntaxError (Python Style.parse).
    Theme(const std::map<std::string, std::string>& definitions, bool inherit = true)
        : styles_(inherit ? default_styles() : std::map<std::string, Style>{}) {
        for (const auto& [name, def] : definitions)
            styles_[name] = parse_style_def(def);
    }
    const Style* find(std::string_view name) const {
        auto it = styles_.find(std::string(name));
        return it == styles_.end() ? nullptr : &it->second;
    }
    const std::map<std::string, Style>& styles() const noexcept { return styles_; }
    // Python Theme.config: an INI "[styles]" section, sorted, "name = <Style repr>".
    std::string config() const;
private:
    std::map<std::string, Style> styles_;
};

class Console;
class StatusContext;  // forward decl: Console::status returns it by value

// RAII scope for Console::use_theme (Python's context manager): pushes the
// theme on construction, pops it on destruction.
class RICH_EXPORT ThemeScope {
public:
    ThemeScope(ThemeScope&&) noexcept = default;
    ThemeScope& operator=(ThemeScope&&) noexcept = default;
    ThemeScope(const ThemeScope&) = delete;
    ThemeScope& operator=(const ThemeScope&) = delete;
    ~ThemeScope();
private:
    friend class Console;
    explicit ThemeScope(Console& c) : console_(&c) {}
    Console* console_;
};

// Python rich.console.RenderHook: a hook into the render process. Pushed
// via Console::push_render_hook; every print/log takes a snapshot of the
// hook stack and passes its renderable list through each hook (in order)
// before rendering — hooks may replace, duplicate, or drop renderables
// (Python Live uses this for in-place re-rendering).
class RICH_EXPORT RenderHook {
public:
    virtual ~RenderHook() = default;
    virtual std::vector<AnyRenderable> process_renderables(
        const std::vector<AnyRenderable>& renderables) = 0;
};

// Forward declarations (defined below Console, used as its return types).
class Capture;
class ScreenContext;
class Control;

namespace pager {
class Pager;
class SystemPager;
class PagerContext;
}

namespace live {
class Live;
}

// Python rich.console.Region: an x/y/width/height screen rectangle used by
// Console.update_screen (nullopt region = the entire screen).
struct Region {
    int x{0};
    int y{0};
    int width{0};
    int height{0};
};

// Python rich.console.ScreenUpdate: render pre-rendered lines at an offset —
// a CursorMoveTo(x, y+offset) control before each line. (render/measure are
// defined after the Control class.)
struct ScreenUpdate {
    std::vector<std::vector<Segment>> lines;
    int x{0};
    int y{0};
};

namespace detail {
// Python Console ctor: COLUMNS/LINES are honored only when the value is all
// digits (str.isdigit); empty or overflowing values are ignored.
inline std::optional<size_t> env_size(const char* name) noexcept {
    const char* v = std::getenv(name);
    if (v == nullptr || *v == '\0') return std::nullopt;
    size_t n = 0;
    for (const char* p = v; *p; ++p) {
        if (*p < '0' || *p > '9') return std::nullopt;
        if (n > (std::numeric_limits<size_t>::max() - 9) / 10) return std::nullopt;
        n = n * 10 + static_cast<size_t>(*p - '0');
    }
    return n;
}
} // namespace detail

// Python rich.console.detect_legacy_windows: true when stdout is a Windows
// console without VT processing (GetConsoleMode failure counts as legacy,
// mirroring Python's vt=False on LegacyWindowsError); always false on POSIX.
// The Console ctor resolves ConsoleOptions.legacy_windows (nullopt) through
// this, like Python's `legacy_windows=None`.
RICH_EXPORT bool detail_detect_legacy_windows() noexcept;

// Python rich.console.detect_legacy_windows (public).
inline bool detect_legacy_windows() noexcept { return detail_detect_legacy_windows(); }

// Python rich._windows.WindowsConsoleFeatures (re-exported by rich.console).
// vt = ENABLE_VIRTUAL_TERMINAL_PROCESSING on the stdout console (a
// GetConsoleMode failure — piped/redirected stdout — is vt=false, like
// Python's LegacyWindowsError path); truecolor = Windows 10 build >= 15063
// (Python: sys.getwindowsversion). Non-Windows: both false.
struct RICH_EXPORT WindowsConsoleFeatures {
    bool vt{false};
    bool truecolor{false};
};
RICH_EXPORT WindowsConsoleFeatures get_windows_console_features() noexcept;

class RICH_EXPORT Console {
public:
    explicit Console(std::ostream& os = std::cout, ConsoleOptions options = {}) noexcept
        : os_(os), options_(options), theme_stack_{default_styles()},
          legacy_windows_(options_.legacy_windows
                              ? *options_.legacy_windows
                              : detail_detect_legacy_windows()) {
        // Python Console ctor: when width/height are not set (C++ 0 = auto),
        // the COLUMNS/LINES env vars are read; non-numeric values are
        // ignored (Python str.isdigit()). COLUMNS is decremented by one on
        // legacy Windows, mirroring Python's int(columns) - self.legacy_windows.
        if (options_.width == 0) {
            if (const std::optional<size_t> c = detail::env_size("COLUMNS"))
                options_.width = *c - (legacy_windows_ ? 1 : 0);
        }
        if (options_.height == 0) {
            if (const std::optional<size_t> l = detail::env_size("LINES"))
                options_.height = *l;
        }
    }

    void print(const AnyRenderable& ar);
    void print(std::string_view markup_text);
    void rule(std::string_view title = "");
    // Python Console.out(*objects, sep=" ", end="\n"): low-level write —
    // join with the separator, no markup, no wrap, no crop.
    void out(std::string_view text, const char* end = "\n");
    template<class... Args>
    void out(Args... args) {
        std::string joined;
        for (const auto& a : {args...}) {
            if (!joined.empty()) joined += " ";
            joined += std::string(a);
        }
        // string_view lvalue: exact-match tie with the variadic overload
        // resolves to the non-template (avoids infinite recursion).
        out(std::string_view(joined));
    }
    // Python Console.line(count): print(NewLine(count)) — `count` newlines.
    // NewLine is not str/Text, so no end is appended.
    void line(size_t count = 1);
    // Python Console.print_json: print the JSON renderable (indent=2).
    void print_json(std::string_view json_str);
    // Python Console.save_text/save_html/save_svg: export the console
    // contents to a file. clear (default true) empties the record buffer
    // afterwards — Python's export_* default.
    void save_text(const std::string& path, bool clear = true);
    void save_html(const std::string& path, bool clear = true,
                   const terminal_theme::TerminalTheme* theme = nullptr,
                   const std::string& code_format = "",
                   bool inline_styles = false);
    void save_svg(const std::string& path, bool clear = true,
                  const std::string& title = "Rich",
                  const terminal_theme::TerminalTheme* theme = nullptr,
                  const std::string& code_format = "",
                  double font_aspect_ratio = 0.61,
                  const std::string& unique_id = "");
    // Python Console.status: RAII status spinner bound to this console
    // (Status = transient Live over a Spinner). A non-interactive console
    // renders nothing (parity with Python's transient Live).
    StatusContext status(std::string description, const char* spinner = "dots",
                         double speed = 0.0);
    // Python rich.reconfigure: replace this console's options with a fresh
    // set (the stream is fixed in C++; Python's global console is stdout).
    void reconfigure(ConsoleOptions options);
    // Python Console.push_render_hook: append a hook to the stack (print/log
    // apply hooks in push order; the snapshot is taken at call time, so a
    // hook pushed mid-render does not affect the in-flight render).
    void push_render_hook(std::shared_ptr<RenderHook> hook);
    // Python Console.pop_render_hook: remove the last pushed hook.
    void pop_render_hook();

    // Python Console.set_alt_screen: write the alt-screen control code (via
    // control(), so a dumb terminal receives nothing) and track the state;
    // returns true when is_terminal and not legacy_windows (Python sets the
    // flag even when the dumb guard swallows the bytes).
    bool set_alt_screen(bool enable = true);
    // Python Console.is_alt_screen.
    bool is_alt_screen() const noexcept { return is_alt_screen_; }
    // Python Console.set_live: push a Live onto the console's live stack
    // (Live context managers use this); true when it became the topmost.
    // Python Console.clear_live: pop the top live (out_of_range when empty,
    // Python IndexError). The stack holds non-owning pointers.
    bool set_live(live::Live& live);
    void clear_live();
    // Python Console.set_window_title: write Control.title (ESC]0;title BEL)
    // on a terminal and return true; no-op returning false otherwise.
    bool set_window_title(const std::string& title);
    // Python Console.update_screen: render `renderable` — whole screen when
    // region is nullopt (x=y=0, dimensions = options width, options height or
    // console height), otherwise the region's x/y/width/height — then write
    // the lines via update_screen_lines. Throws runtime_error unless the
    // console is in alt screen (Python NoAltScreen).
    void update_screen(const AnyRenderable& renderable,
                       std::optional<Region> region = std::nullopt,
                       const std::optional<Options>& options = std::nullopt);
    // Python Console.update_screen_lines: write pre-rendered lines with a
    // CursorMoveTo(x, y+offset) before each line (ScreenUpdate). Same
    // NoAltScreen guard.
    void update_screen_lines(const std::vector<std::vector<Segment>>& lines,
                             int x = 0, int y = 0);
    // Python Console.pager: context manager that diverts prints to a pager.
    // p=nullptr uses SystemPager (Python None -> SystemPager()); styles=False
    // strips styles from the paged content, links=False strips links (both
    // false by default). Divergence: the RAII scope shows the content even
    // when the scope is left by exception (Python skips show then).
    pager::PagerContext pager(pager::Pager* p = nullptr, bool styles = false,
                              bool links = false);
    // Python Console.log: [time] message [path:line] grid row. Time column
    // styled log.time (dim cyan), path styled log.path (dim), message
    // overflow=fold at the available width; repeated times are blanked.
    void log(std::initializer_list<std::string_view> objects, LogOptions opts = {});
    // Renderable overload: message comes from a pre-built renderable (e.g. a
    // Highlighter output) instead of markup strings — Python's
    // console.log(renderable) path.
    void log(const AnyRenderable& object, LogOptions opts = {});

    // Python Console.input: print the prompt (markup, no trailing newline —
    // recorded like any print), then read one line from stdin (echo disabled
    // while `password`). Returns the line without its trailing newline; an
    // immediate EOF yields "" and sets *eof_out (Python raises EOFError).
    // A partial line followed by EOF is still returned (eof_out stays false),
    // matching Python.
    std::string input(std::string_view prompt = "", bool markup = true,
                      bool password = false, bool* eof_out = nullptr);

    // Python Console.capture: RAII scope diverting print/log output into an
    // in-memory buffer (not written to the stream, not recorded); get()
    // returns the rendered text once the scope exits.
    Capture capture();
    // Python Console.screen: RAII alternate-screen scope. Enters/leaves the
    // alt screen (writes the control codes to the stream) when the console is
    // a real terminal; `style` tints the padding, `hide_cursor` hides the
    // cursor while active. update() re-renders the content.
    ScreenContext screen(bool hide_cursor = true, std::string style = "");

    // Python Console.get_style: the top theme entry wins; a miss falls back
    // to parsing `name` as a style definition, then to `default` (resolved
    // the same way, recursively). Nothing matches -> std::runtime_error
    // (Python: MissingStyle). Empty name yields the empty style.
    Style get_style(std::string_view name, std::string_view default_name = "") const;
    // Python Console.push_theme: the new entry is {current, **theme} when
    // inherit, else a copy of the theme. pop_theme removes the top entry;
    // popping the base theme throws std::runtime_error (ThemeStackError).
    void push_theme(const Theme& theme, bool inherit = true);
    void pop_theme();
    ThemeScope use_theme(const Theme& theme, bool inherit = true);

    // Write raw bytes (VT escapes, etc.) directly to the underlying stream.
    // Not recorded in export_text(); intended for live animation only.
    void write_raw(std::string_view text) {
        os_ << text;
        os_.flush();
    }

    // Python Console.control: render a Control renderable through the normal
    // output path (written to the stream, recorded, and captured like any
    // print). No-op on a dumb terminal (Python Console.control guard).
    void control(const Control& c);

    size_t width() const noexcept { return options_.width; }
    size_t height() const noexcept { return options_.height; }
    bool legacy_windows() const noexcept { return legacy_windows_; }
    bool ascii_only() const noexcept { return options_.ascii_only; }
    bool safe_box() const noexcept { return options_.safe_box; }
    // Python Console.is_terminal: force_terminal wins; otherwise true only
    // for C stdio streams attached to a TTY (ostringstream/file -> false).
    bool is_terminal() const;
    // Python Console.is_dumb_terminal: exactly TERM == "dumb" (no TERM ->
    // false). Control codes (alt screen, cursor) are suppressed on dumb.
    bool is_dumb_terminal() const;
    // Python Console.is_interactive: is_terminal AND not dumb (the Python
    // ctor computes it from those two; force_interactive unset). A
    // forced-terminal file console counts — Live/Progress re-render in
    // place for it.
    bool is_interactive() const;
    // Python Console._color_system: explicit option wins; auto-detect is
    // nullopt for non-TTY/dumb terminals (=> render plain, no SGR, no links)
    // and a platform default (truecolor) on a TTY.
    std::optional<ColorSystem> active_color_system() const;
    // Python Console.no_color: explicit option wins, else NO_COLOR env var.
    bool no_color() const;
    std::string export_text() const;
    // Python Console.export_html(theme=None, clear=True, code_format=None,
    // inline_styles=False). theme: nullptr -> DEFAULT_TERMINAL_THEME. clear:
    // empty the record buffer afterwards (Python default). code_format: ""
    // -> CONSOLE_HTML_FORMAT template. Non-const: clear mutates the record.
    // Link styles render as <a href>/<a class> (Python export_html).
    std::string export_html(bool inline_styles = false,
                            const terminal_theme::TerminalTheme* theme = nullptr,
                            bool clear = true,
                            const std::string& code_format = "");
    // Terminal snapshot as SVG (Python Rich Console.export_svg parity).
    // Python signature: export_svg(title="Rich", theme=None, clear=True,
    // code_format=CONSOLE_SVG_FORMAT, font_aspect_ratio=0.61, unique_id=None).
    // theme: nullptr -> SVG_EXPORT_THEME. code_format: "" -> the default
    // template. Requires record=true. unique_id: deterministic id prefix
    // (default: derived from content via adler32, like Python).
    std::string export_svg(const std::string& title = "Rich",
                           const std::string& unique_id = "",
                           const terminal_theme::TerminalTheme* theme = nullptr,
                           bool clear = true,
                           double font_aspect_ratio = 0.61,
                           const std::string& code_format = "");
    // Segment-level access to the recorded buffer (styles preserved).
    const std::vector<Segment>& recorded_segments() const noexcept { return record_segments_; }
    // Python Console.render_lines parity: render each renderable at `opt`,
    // apply `style` to every segment when truthy (Segment.apply_style:
    // `style + segment.style`, None-style segments take the base), split at
    // '\n', crop lines longer than opt.width at cell boundaries and pad
    // shorter lines with a pad segment (style = `style`, or the None-style
    // sentinel when `style` is null).
    std::vector<std::vector<Segment>> render_lines(
        const std::vector<AnyRenderable>& renderables, const Options& opt,
        const Style* style, bool pad = true) const;
    // The effective render width (options width, or terminal detection when
    // unset) — what print/log/rule use.
    size_t active_width() const noexcept;

private:
    friend class Capture;
    friend class ScreenContext;
    friend class pager::PagerContext;
    // Write a flattened segment stream (SGR per active color system, plain
    // otherwise; records when options_.record). Shared by print/log. While a
    // capture scope is active the bytes go to the capture buffer instead of
    // the stream/record (Python: _enter_buffer/_render_buffer semantics).
    void emit_segments(const std::vector<Segment>& segs);
    void begin_capture();
    std::string end_capture();
    std::ostream& os_;
    ConsoleOptions options_;
    bool legacy_windows_{false};  // resolved from options (nullopt -> detect)
    std::string record_buffer_;
    std::vector<Segment> record_segments_;
    std::string last_log_time_;  // omit_repeated_times state (per instance)
    // Python Console._thread_locals.theme_stack: base entry = Theme()
    // (DEFAULT_STYLES); push_theme appends merged entries, get reads the top.
    std::vector<std::map<std::string, Style>> theme_stack_;
    // Python Console._render_hooks: stack of render hooks (shared_ptr so
    // hooks may be held by the console and the caller).
    std::vector<std::shared_ptr<RenderHook>> render_hooks_;
    // Python Console._is_alt_screen / _live_stack (non-owning).
    bool is_alt_screen_{false};
    std::vector<live::Live*> live_stack_;
    bool capturing_{false};
    std::string capture_buffer_;
};

// Forward decl (core/Status.h defines it; rich_core.h keeps the dependency
// out of the header so Status.h can include it).
namespace status { class Status; }

// Python Console.status / rich.status.Status: an RAII status spinner bound
// to a console (Status = transient Live over a Spinner). A non-interactive
// console renders nothing at all — parity with Python's transient Live,
// which never emits a frame there. Interactive consoles run the
// status::Status animation (approximation of the Live spinner, see the
// Live/Status matrix notes).
class RICH_EXPORT StatusContext {
public:
    StatusContext(std::string description, Console& con,
                  const char* spinner, double speed);
    ~StatusContext();
    StatusContext(const StatusContext&) = delete;
    StatusContext& operator=(const StatusContext&) = delete;
    StatusContext(StatusContext&& o) noexcept : status_(std::move(o.status_)) {}
    StatusContext& operator=(StatusContext&& o) noexcept;
private:
    std::shared_ptr<status::Status> status_;
};

// Python rich.console.Capture: RAII wrapper for Console::capture().
// get() ends the capture if still active and returns the rendered text
// (Python raises CaptureError before exit instead of ending); the
// destructor ends it as a safety net if get() was never called.
class RICH_EXPORT Capture {
public:
    // Only one owner ends the capture: the move source is disowned.
    explicit Capture(Console& c) : console_(&c) {
        console_->begin_capture();
    }
    Capture(Capture&& o) noexcept
        : console_(o.console_), result_(std::move(o.result_)), ended_(o.ended_) {
        o.console_ = nullptr;
    }
    Capture& operator=(Capture&&) noexcept = delete;
    Capture(const Capture&) = delete;
    Capture& operator=(const Capture&) = delete;
    ~Capture();
    std::string get() const;

private:
    Console* console_;
    mutable std::string result_;
    mutable bool ended_{false};
};

namespace pager {

// Python rich.pager.Pager: base class for a pager.
class RICH_EXPORT Pager {
public:
    virtual ~Pager() = default;
    // Python Pager.show(content).
    virtual void show(const std::string& content) = 0;
};

// Python rich.pager.SystemPager: show content in the system pager (Python:
// pydoc.pager — honors $PAGER, falls back to `more`). Best-effort port: pipe
// the content into the pager command's stdin via popen; when the pager cannot
// be spawned, fall back to stdout (pydoc's fallback). Live-TTY behavior, not
// oracle-able — use a custom Pager subclass for deterministic output.
class RICH_EXPORT SystemPager : public Pager {
public:
    void show(const std::string& content) override;
};

// Python rich.console.PagerContext: Console.pager() scope. Entering begins
// buffering (prints are neither written to the stream nor recorded); on exit
// the captured bytes are optionally stripped of SGR (styles=False) and/or
// OSC-8 links (links=False) and handed to the pager (non-owning; the caller
// keeps it alive — nullptr selects the built-in SystemPager, Python
// None -> SystemPager()).
class RICH_EXPORT PagerContext {
public:
    PagerContext(Console& c, Pager* pager, bool styles, bool links)
        : console_(&c), external_(pager), styles_(styles), links_(links) {
        // Python PagerContext.__enter__ -> console._enter_buffer().
        console_->begin_capture();
    }
    // Only one owner ends the scope: the move source is disowned.
    PagerContext(PagerContext&& o) noexcept
        : console_(o.console_), external_(o.external_), styles_(o.styles_),
          links_(o.links_), ended_(o.ended_) {
        o.console_ = nullptr;
    }
    PagerContext& operator=(PagerContext&&) noexcept = delete;
    PagerContext(const PagerContext&) = delete;
    PagerContext& operator=(const PagerContext&) = delete;
    ~PagerContext();

private:
    Console* console_;
    Pager* external_{nullptr};
    SystemPager system_pager_;  // used when external_ is null
    bool styles_{true};
    bool links_{true};
    bool ended_{false};
};

}  // namespace pager

// Python rich.screen.Screen: fills the terminal (options width x console
// height) with the child renderables (Python Group), padding short lines and
// adding blank lines in `style`; lines join with "\n" ("\n\r" in
// application_mode). No trailing newline.
struct RICH_EXPORT Screen {
    std::vector<AnyRenderable> renderables;  // Python Group(*renderables)
    std::string style;                       // padding style name/def ("" = none)
    bool application_mode{false};
};
inline std::vector<Segment> render_item(const Screen& screen, const Console& con,
                                        const Options& opt) {
    // Python Screen.__rich_console__: options.size -> (width, console
    // height); render_lines already crops to height and pads short lines to
    // width with `style` (set_shape is then a no-op).
    Style resolved;
    const Style* style =
        screen.style.empty() ? nullptr : &(resolved = con.get_style(screen.style));
    Options ro{opt};
    ro.height = (con.height() > 0) ? con.height() : 25;
    auto lines = con.render_lines(screen.renderables, ro, style, true);
    std::vector<Segment> out;
    for (size_t i = 0; i < lines.size(); ++i) {
        out.insert(out.end(), lines[i].begin(), lines[i].end());
        if (i + 1 < lines.size())
            out.push_back({screen.application_mode ? "\n\r" : "\n",
                           detail::kNoneStyle()});
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const Screen& screen, const Console& con,
                                              const Options& opt) {
    // No __rich_measure__ in Python; the screen is always options-size wide
    // and console-height tall.
    (void)screen;
    return {opt.width, (con.height() > 0) ? con.height() : 25};
}

// Python rich.console.Group: a composite renderable. Renders each child in
// turn with the SAME options (yield from renderables — a plain vertical
// stack, each child independently wrapped). Measures via
// measure_renderables (Measurement.reduce_min: min of the minimums, min of
// the maximums) when fit=True; fit=False measures the full available width.
// Passes through Console.print unchanged (not Text/str, so no sep-join).
struct RICH_EXPORT Group {
    std::vector<AnyRenderable> renderables;
    bool fit{true};

    Group() = default;
    explicit Group(std::vector<AnyRenderable> rs, bool fit = true)
        : renderables(std::move(rs)), fit(fit) {}
};
inline std::vector<Segment> render_item(const Group& g, const Console& con, const Options& opt) {
    std::vector<Segment> out;
    for (const auto& child : g.renderables) {
        auto segs = child.render(con, opt);
        out.insert(out.end(), segs.begin(), segs.end());
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const Group& g, const Console& con,
                                              const Options& opt) {
    // Python: fit -> measure_renderables, else Measurement(max_width, max_width).
    // measure_renderables = Measurement(max of the minimums, max of the
    // maximums) — NOT reduce_min (that name is a historical misnomer).
    if (!g.fit)
        return {opt.width, opt.width};
    size_t min_w = 0, max_w = 0;
    bool first = true;
    for (const auto& child : g.renderables) {
        auto m = child.measure(con, opt);
        if (first) {
            min_w = m.first;
            max_w = m.second;
            first = false;
        } else {
            if (m.first > min_w) min_w = m.first;
            if (m.second > max_w) max_w = m.second;
        }
    }
    if (first)
        return {0, 0};  // Python measure_renderables on an empty iterable
    return {min_w, max_w};
}

// Python rich.segment.ControlType — the control codes rich renders.
enum class ControlType {
    Bell,               // \x07
    CarriageReturn,     // \r
    Home,               // ESC[H
    Clear,              // ESC[2J
    ShowCursor,         // ESC[?25h
    HideCursor,         // ESC[?25l
    EnableAltScreen,    // ESC[?1049h
    DisableAltScreen,   // ESC[?1049l
    CursorUp,           // ESC[{n}A
    CursorDown,         // ESC[{n}B
    CursorForward,      // ESC[{n}C
    CursorBackward,     // ESC[{n}D
    CursorMoveToColumn, // ESC[{x+1}G
    CursorMoveTo,       // ESC[{y+1};{x+1}H
    EraseInLine,        // ESC[{mode}K] (0..2)
    SetWindowTitle,     // ESC]0;{title}\x07
};

// Python rich.segment.ControlCode: (ControlType, *parameters).
struct RICH_EXPORT ControlCode {
    ControlType type{ControlType::Home};
    int param{0};      // n / x / erase mode / column
    int param2{0};     // CursorMoveTo: y
    std::string title; // SetWindowTitle
};

// Python rich.control.Control: a renderable that inserts raw control codes.
// Rendered as a single style-None segment; empty renders nothing.
class RICH_EXPORT Control {
public:
    Control() = default;
    explicit Control(std::vector<ControlCode> codes);

    static Control bell();
    static Control home();
    static Control move(int x = 0, int y = 0);
    static Control move_to_column(int x, int y = 0);
    static Control move_to(int x, int y);
    static Control clear();
    static Control show_cursor(bool show);
    static Control alt_screen(bool enable);  // enable -> also Home
    static Control title(std::string title);
    // Python LiveRender.restore_cursor: \r then (ESC[1A ESC[2K) * height —
    // erase the rendered region and move the cursor up over it (transient
    // Live/Progress stop).
    static Control restore_cursor(size_t height);
    // Python LiveRender.position_cursor: \r ESC[2K then (ESC[1A ESC[2K) *
    // (height - 1) — jump to the top of the previously rendered region
    // before re-rendering (interactive Live/Progress refresh).
    static Control position_cursor(size_t height);

    // Python Control.__str__: the rendered escape bytes.
    std::string str() const noexcept { return text_; }
    bool empty() const noexcept { return text_.empty(); }

private:
    std::string text_;
};
inline std::vector<Segment> render_item(const Control& c, const Console&, const Options&) {
    return c.empty() ? std::vector<Segment>{}
                     : std::vector<Segment>{{c.str(), detail::kNoneStyle()}};
}
inline std::pair<size_t, size_t> measure_item(const Control& c, const Console&,
                                              const Options&) {
    // Python Control has no __rich_measure__; codes are non-printing.
    (void)c;
    return {0, 0};
}

inline std::vector<Segment> render_item(const ScreenUpdate& su, const Console&,
                                        const Options&) {
    std::vector<Segment> out;
    for (size_t i = 0; i < su.lines.size(); ++i) {
        out.push_back({Control::move_to(su.x, su.y + static_cast<int>(i)).str(),
                       detail::kNoneStyle()});
        for (const auto& s : su.lines[i]) out.push_back(s);
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const ScreenUpdate&, const Console&,
                                              const Options&) {
    // Python ScreenUpdate has no __rich_measure__.
    return {0, 0};
}

// Python rich.control module helpers (operate on raw control bytes 7,8,11,12,13).
RICH_EXPORT std::string strip_control_codes(std::string_view text);
RICH_EXPORT std::string escape_control_codes(std::string_view text);

// Python rich.console.ScreenContext: RAII wrapper for Console::screen().
// Enters the alt screen on construction (and hides the cursor), leaves it in
// the destructor. Entering only writes control codes when the console is a
// real terminal (not legacy Windows, not a dumb terminal) — otherwise it is
// an inert scope.
class RICH_EXPORT ScreenContext {
public:
    // Only one owner leaves the alt screen: the move source is disowned.
    explicit ScreenContext(Console& c, bool hide_cursor, std::string style);
    ScreenContext(ScreenContext&& o) noexcept
        : console_(o.console_), screen_(std::move(o.screen_)),
          hide_cursor_(o.hide_cursor_), changed_(o.changed_) {
        o.console_ = nullptr;
    }
    ScreenContext& operator=(ScreenContext&&) noexcept = delete;
    ScreenContext(const ScreenContext&) = delete;
    ScreenContext& operator=(const ScreenContext&) = delete;
    ~ScreenContext();
    // Python ScreenContext.update: replace the content (empty = keep) and/or
    // the style (nullopt = keep), then console.print(screen, end="").
    void update(std::vector<AnyRenderable> renderables = {},
                std::optional<std::string> style = std::nullopt);

private:
    Console* console_;
    Screen screen_;
    bool hide_cursor_{true};
    bool changed_{false};
};

// Core types above are complete here. The wrapping engine (Text.h) needs
// Segment/Style/Options/Console defined, and the render helpers below need
// the engine — so Text.h is pulled in at global scope between the two.
// parse_markup is forward-declared: text::Text::from_markup (in Text.h)
// calls it before its definition below. Python markup.render(markup, style,
// emoji, emoji_variant): `style` is the base style under every span, `emoji`
// gates :shortcode: replacement, `emoji_variant` the default -text/-emoji.
RICH_EXPORT std::vector<Segment> parse_markup(
    std::string_view sv, std::string_view style = "", bool emoji = true,
    std::string_view emoji_variant = "");
} // namespace rich

#include <Text.h>

namespace rich {

// Pipe composition
template <typename F>
AnyRenderable operator|(AnyRenderable lhs, F&& rhs) {
    return rhs(std::move(lhs));
}

// Text primitive
struct Text {
    std::string content;
    Style style;
    // Python Text.from_ansi: decode ANSI escapes into a single styled run,
    // joining lines with "\n"; the base style is applied under every run, so
    // the result carries base + the last in-effect style. (Python's
    // justify/overflow/no_wrap/end/tab_size kwargs have no equivalent on the
    // C++ renderable Text.)
    static RICH_EXPORT Text from_ansi(const std::string& text, const Style& style = {});
};
inline std::vector<Segment> render_item(const Text& t, const Console&, const Options& opt) {
    // Python Text.__rich_console__: wrap at console width (cell-aware), join
    // lines with style-None newlines, append the end ("\n").
    size_t width = (opt.width > 0) ? opt.width : 80;
    std::vector<Segment> single{{t.content, t.style}};
    auto out = text::wrap_detail::wrap_styled(single, width, opt.overflow,
                                              detail::kNoneStyle(), opt.no_wrap);
    out.push_back({"\n", detail::kNoneStyle()});
    return out;
}
inline std::pair<size_t, size_t> measure_item(const Text& t, const Console&, const Options&) {
    // Python Text.__rich_measure__: min = longest word's cell width,
    // max = widest line's cell width.
    size_t max_line = 0, longest_word = 0;
    {
        std::string cur;
        for (char c : t.content) {
            if (c == '\n') {
                max_line = std::max(max_line, unicode::string_cell_len(cur));
                cur.clear();
            } else cur.push_back(c);
        }
        max_line = std::max(max_line, unicode::string_cell_len(cur));
    }
    for (const auto& w : text::wrap_detail::words(t.content)) {
        std::string_view core = w.text;
        while (!core.empty() && (core.back() == ' ' || core.back() == '\t'))
            core.remove_suffix(1);
        longest_word = std::max(longest_word, unicode::string_cell_len(core));
    }
    return {std::min(longest_word, max_line), max_line};
}

// StyledText primitive
// end: Python Text's trailing `end` (default "\n" — emitted as a None-style
// segment after the wrapped content; empty = no trailing newline, cf.
// console.print(..., end="")).
struct StyledText {
    std::string content;
    std::string end{"\n"};
};
// Python rich.markup.render — see the forward declaration above (defaults
// live on the first declaration).
RICH_EXPORT std::vector<Segment> parse_markup(
    std::string_view sv, std::string_view style, bool emoji,
    std::string_view emoji_variant);
// Python rich.console.render_markup (alias of rich.markup.render): parse a
// markup string into styled segments.
inline std::vector<Segment> render_markup(std::string_view sv,
                                          std::string_view style = "",
                                          bool emoji = true,
                                          std::string_view emoji_variant = "") {
    return parse_markup(sv, style, emoji, emoji_variant);
}
// Python rich.markup.escape: escape literal "[" so text survives markup
// parsing ("a [b]" -> "a \\[b]"; a bare "]" never opens a tag).
RICH_EXPORT std::string markup_escape(std::string_view sv);
// Emoji shortcode replacement (":smile:" -> UTF-8 emoji), Python Rich
// _emoji_replace parity. Defined in rich_core.cpp on top of the generated
// EmojiTable.h (kept out of this header for compile times).
RICH_EXPORT std::string emoji_replace(std::string_view text);
inline std::vector<Segment> render_item(const StyledText& t, const Console&, const Options& opt) {
    // Python markup.render: a string with no '[' becomes Text(text,
    // style="") with no spans → Segment(text) carries style=None, while
    // markup strings render gap pieces with an explicit empty Style().
    // Emoji shortcodes are replaced in both paths (Python applies
    // _emoji_replace to each text chunk). The result is a Text, so the
    // segment stream is cell-wrapped at the console width with style-None
    // inter-line newlines plus the trailing end ("\n").
    size_t width = (opt.width > 0) ? opt.width : 80;
    if (t.content.find('[') == std::string::npos) {
        std::string text = emoji_replace(t.content);
        auto out = text::wrap_detail::wrap_styled({{text, detail::kNoneStyle()}}, width,
                                                  opt.overflow, detail::kNoneStyle(),
                                                  opt.no_wrap);
        if (!t.end.empty()) out.push_back({t.end, detail::kNoneStyle()});
        return out;
    }
    auto segs = parse_markup(t.content);
    auto out = text::wrap_detail::wrap_styled(segs, width, opt.overflow,
                                              detail::kNoneStyle(), opt.no_wrap);
    if (!t.end.empty()) out.push_back({t.end, detail::kNoneStyle()});
    return out;
}
inline std::pair<size_t, size_t> measure_item(const StyledText& t, const Console&, const Options&) {
    // Python Text.__rich_measure__ over the PLAIN content: markup tags carry
    // no width, so parse first and measure the stripped text.
    std::string plain;
    for (auto& s : parse_markup(t.content)) plain += s.text;
    size_t max_line = 0, longest_word = 0;
    {
        std::string cur;
        for (char c : plain) {
            if (c == '\n') {
                max_line = std::max(max_line, unicode::string_cell_len(cur));
                cur.clear();
            } else cur.push_back(c);
        }
        max_line = std::max(max_line, unicode::string_cell_len(cur));
    }
    for (const auto& w : text::wrap_detail::words(plain)) {
        std::string_view core = w.text;
        while (!core.empty() && (core.back() == ' ' || core.back() == '\t'))
            core.remove_suffix(1);
        longest_word = std::max(longest_word, unicode::string_cell_len(core));
    }
    return {std::min(longest_word, max_line), max_line};
}

// Rule primitive
struct Rule {
    std::string title;
    size_t width{0};
    std::string characters; // Python characters (line glyph run; default "─")
    std::string style;      // Python style (default: theme "rule.line")
    enum class Align { Left, Center, Right };
    Align align{Align::Center}; // Python align (default center)
};
RICH_EXPORT std::vector<Segment> render_item(const Rule& r, const Console& c, const Options& o);
RICH_EXPORT std::pair<size_t, size_t> measure_item(const Rule& r, const Console& c, const Options& o);

// Python rich.styled.Styled: apply a console-resolved style (get_style) to
// an arbitrary renderable's segments (Segment.apply_style: base +
// segment.style; style-None segments take the base — in rich, Style + None
// == Style). Python Text renders each line as one styled segment and the
// console re-emits every '\n' as a standalone style-None segment, so newlines
// are re-emitted style-None here regardless of how the inner render splits
// them (kNoneStyle is the identity for Style::operator+).
struct Styled {
    AnyRenderable inner;
    std::string style_name;  // resolved via console.get_style (theme + parse)
};
inline std::vector<Segment> render_item(const Styled& s, const Console& con,
                                        const Options& opt) {
    const Style base = con.get_style(s.style_name, "");
    const bool apply = base.truthy();
    std::vector<Segment> out;
    for (const auto& seg : s.inner.render(con, opt)) {
        size_t start = 0;
        for (;;) {
            const size_t nl = seg.text.find('\n', start);
            const bool last = (nl == std::string::npos);
            const size_t len = last ? seg.text.size() - start : nl - start;
            if (len > 0)
                out.push_back({seg.text.substr(start, len),
                               apply ? base + seg.style : seg.style});
            if (last) break;
            out.push_back({"\n", detail::kNoneStyle()});
            start = nl + 1;
        }
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const Styled& s, const Console& con,
                                              const Options& opt) {
    return s.inner.measure(con, opt);  // Python: child's measurement
}

// Python rich.console.NewLine: renders `count` newlines; not str/Text, so
// print() appends no end.
struct NewLine {
    size_t count{1};
};
inline std::vector<Segment> render_item(const NewLine& nl, const Console&,
                                        const Options&) {
    return {Segment{std::string(nl.count, '\n'), detail::kNoneStyle()}};
}
inline std::pair<size_t, size_t> measure_item(const NewLine& nl, const Console&,
                                              const Options&) {
    return {1, nl.count};
}

// Renderable for Console.out: raw text — no markup, no wrap, no crop,
// custom end.
struct OutText {
    std::string content;
    std::string end{"\n"};
};
inline std::vector<Segment> render_item(const OutText& t, const Console&,
                                        const Options& opt) {
    const size_t width = (opt.width > 0) ? opt.width : 80;
    // Python out(): no_wrap=True, overflow="ignore", crop=False — expand
    // tabs, no divide, no truncate, no rstrip. Overflow::Fold stands in for
    // "ignore" (with no_wrap no divide happens anyway; Fold is the
    // non-truncating overflow).
    auto out = text::wrap_detail::wrap_styled(
        {{t.content, detail::kNoneStyle()}}, width, Overflow::Fold,
        detail::kNoneStyle(), /*no_wrap=*/true);
    out.push_back({t.end, detail::kNoneStyle()});
    return out;
}
inline std::pair<size_t, size_t> measure_item(const OutText& t, const Console&,
                                              const Options&) {
    size_t max_line = 0, line = 0;
    for (const char ch : t.content) {
        if (ch == '\n') { max_line = std::max(max_line, line); line = 0; }
        else ++line;
    }
    max_line = std::max(max_line, line);
    return {max_line, max_line};
}

} // namespace rich
