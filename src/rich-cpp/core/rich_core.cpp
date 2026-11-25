#include "rich_core.h"
#include "Svg.h"
#include "Html.h"
#include "Emoji.h"
#include "Palette.h"
#include "Ansi.h"
#include "Status.h"
#include <json/Json.h>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <array>
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  define NOMINMAX
#  ifndef ENABLE_ECHO_ON
#    define ENABLE_ECHO_ON 0x0004L  // wincon.h, absent from some SDK copies
#  endif
#  include <windows.h>
#  include <io.h>
#  include <process.h>  // popen/pclose (SystemPager)
#else
#  include <unistd.h>
#  include <sys/ioctl.h>
#endif

namespace rich {
std::string emoji_replace(std::string_view text) { return emoji::replace(text); }
} // namespace rich

namespace rich {

// Python rich._palettes — module-level Palette instances.
const Palette& windows_palette() {
    static const Palette p(std::vector<ColorTriplet>(detail::kWindowsPalette,
                                                     detail::kWindowsPalette + 16));
    return p;
}
const Palette& standard_palette() {
    static const Palette p(std::vector<ColorTriplet>(detail::kStandardPalette,
                                                     detail::kStandardPalette + 16));
    return p;
}
const Palette& eight_bit_palette() {
    static const Palette p(std::vector<ColorTriplet>(detail::kEightBitPalette,
                                                     detail::kEightBitPalette + 256));
    return p;
}

// Python console.COLOR_SYSTEMS: {"standard", "256", "truecolor", "windows"}.
std::optional<ColorSystem> parse_color_system(std::string_view name) {
    if (name == "standard") return ColorSystem::Standard;
    if (name == "256") return ColorSystem::EightBit;
    if (name == "truecolor") return ColorSystem::Truecolor;
    if (name == "windows") return ColorSystem::Windows;
    return std::nullopt;
}

Text Text::from_ansi(const std::string& text, const Style& style) {
    return text_from_ansi(text, style);
}

// Python Style._add: right operand wins for the boolean attributes it
// explicitly set; colors/bg_color/link take "right or left" (a DEFAULT-typed
// color is truthy in Python, so it wins too); explicit-bit mask is the union.
// kNoneStyle (Python's null style) is the identity.
Style Style::operator+(const Style& o) const {
    if (svg::is_none_style(o)) return *this;
    if (svg::is_none_style(*this)) return o;
    Style r = *this;
    r.explicit_bits = static_cast<uint16_t>(explicit_bits | o.explicit_bits);
    r.bold = (o.explicit_bits & 0x0001) != 0 ? o.bold : r.bold;
    r.dim = (o.explicit_bits & 0x0002) != 0 ? o.dim : r.dim;
    r.italic = (o.explicit_bits & 0x0004) != 0 ? o.italic : r.italic;
    r.underline = (o.explicit_bits & 0x0008) != 0 ? o.underline : r.underline;
    r.reverse = (o.explicit_bits & 0x0010) != 0 ? o.reverse : r.reverse;
    r.strike = (o.explicit_bits & 0x0020) != 0 ? o.strike : r.strike;
    r.blink = (o.explicit_bits & 0x0040) != 0 ? o.blink : r.blink;
    r.blink2 = (o.explicit_bits & 0x0080) != 0 ? o.blink2 : r.blink2;
    r.conceal = (o.explicit_bits & 0x0100) != 0 ? o.conceal : r.conceal;
    r.underline2 = (o.explicit_bits & 0x0200) != 0 ? o.underline2 : r.underline2;
    r.frame = (o.explicit_bits & 0x0400) != 0 ? o.frame : r.frame;
    r.encircle = (o.explicit_bits & 0x0800) != 0 ? o.encircle : r.encircle;
    r.overline = (o.explicit_bits & 0x1000) != 0 ? o.overline : r.overline;
    if (o.color.type != Color::Type::None) r.color = o.color;
    if (o.bg_color.type != Color::Type::None) r.bg_color = o.bg_color;
    if (!o.link.empty()) {
        r.link = o.link;
        r.link_id = o.link_id;
    }
    return r;
}

namespace {
void init_terminal() {
#ifdef _WIN32
    static const bool initialized = []() {
        SetConsoleOutputCP(CP_UTF8);
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD dwMode = 0;
            if (GetConsoleMode(hOut, &dwMode)) {
                dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
                SetConsoleMode(hOut, dwMode);
            }
        }
        return true;
    }();
    (void)initialized;
#endif
}

bool no_color_enabled() {
    const char* nc = std::getenv("NO_COLOR");
    return nc != nullptr && nc[0] != '\0';
}

size_t detect_terminal_width() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            if (width > 0) return static_cast<size_t>(width);
        }
    }
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        return static_cast<size_t>(ws.ws_col);
    }
#endif
    return 80;
}

size_t detect_terminal_height() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            int height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            if (height > 0) return static_cast<size_t>(height);
        }
    }
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0) {
        return static_cast<size_t>(ws.ws_row);
    }
#endif
    return 25;
}

} // namespace

// Python rich._windows.get_windows_console_features:
//   vt = GetConsoleMode succeeds AND the ENABLE_VIRTUAL_TERMINAL_PROCESSING
//   bit is set (Python: `bool(success and console_mode & ENABLE_VTP)`);
//   truecolor = vt AND Windows version > 10 or (10, build >= 15063)
//   (Python: sys.getwindowsversion). A GetConsoleMode failure (piped stdout)
//   is vt=False, like Python's LegacyWindowsError path.
// The build number comes from ntdll RtlGetVersion (loaded dynamically —
// always present on Vista+, returns the real build number, and sidesteps
// the SDK's conditional GetVersionExW declaration).
namespace {
struct RtlVersionInfo {
    unsigned long dwOSVersionInfoLength;
    unsigned long dwMajorVersion;
    unsigned long dwMinorVersion;
    unsigned long dwBuildNumber;
    unsigned long dwPlatformId;
    wchar_t szCSDVersion[128];
};
using RtlGetVersionFn = int(WINAPI*)(RtlVersionInfo*);
}  // namespace

WindowsConsoleFeatures get_windows_console_features() noexcept {
    WindowsConsoleFeatures f;
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return f;
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) return f;
    f.vt = (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
    if (f.vt) {
        const auto fn = reinterpret_cast<RtlGetVersionFn>(
            GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
        if (fn) {
            RtlVersionInfo ver{};
            ver.dwOSVersionInfoLength = sizeof ver;
            if (fn(&ver) == 0)  // STATUS_SUCCESS
                f.truecolor =
                    ver.dwMajorVersion > 10 ||
                    (ver.dwMajorVersion == 10 && ver.dwBuildNumber >= 15063);
        }
    }
#endif
    return f;
}

// Python rich.console.detect_legacy_windows / rich._windows.
// legacy = WINDOWS and not get_windows_console_features().vt.
bool detail_detect_legacy_windows() noexcept {
#ifdef _WIN32
    return !get_windows_console_features().vt;
#else
    return false;
#endif
}

// Python Color.downgrade parity (rich/color.py).
namespace {
// rich._palettes.STANDARD_PALETTE — the 16 "standard" RGB values used for
// nearest-match downgrade.
constexpr std::array<std::array<int, 3>, 16> kStandardPalette = {{
    {0, 0, 0}, {170, 0, 0}, {0, 170, 0}, {170, 85, 0}, {0, 0, 170},
    {170, 0, 170}, {0, 170, 170}, {170, 170, 170}, {85, 85, 85},
    {255, 85, 85}, {85, 255, 85}, {255, 255, 85}, {85, 85, 255},
    {255, 85, 255}, {85, 255, 255}, {255, 255, 255},
}};
// rich._palettes.EIGHT_BIT_PALETTE indices 0-15 (the cube/ramp follow:
// 16-231 = 6x6x6 with levels {0,95,135,175,215,255}, 232-255 = gray 8..238).
constexpr std::array<std::array<int, 3>, 16> kEightBitBase = {{
    {0, 0, 0}, {128, 0, 0}, {0, 128, 0}, {128, 128, 0}, {0, 0, 128},
    {128, 0, 128}, {0, 128, 128}, {192, 192, 192}, {128, 128, 128},
    {255, 0, 0}, {0, 255, 0}, {255, 255, 0}, {0, 0, 255},
    {255, 0, 255}, {0, 255, 255}, {255, 255, 255},
}};

void eight_bit_triplet(int index, int& r, int& g, int& b) {
    if (index < 16) {
        r = kEightBitBase[index][0]; g = kEightBitBase[index][1];
        b = kEightBitBase[index][2];
        return;
    }
    if (index < 232) {
        static const int levels[6] = {0, 95, 135, 175, 215, 255};
        int i = index - 16;
        r = levels[i / 36]; g = levels[(i / 6) % 6]; b = levels[i % 6];
        return;
    }
    int v = 8 + 10 * (index - 232);
    r = g = b = v;
}

// Python colorsys.rgb_to_hls parity (exact C stdlib formulas — the `s < 0.15`
// grayscale branch of downgrade must see bit-identical floats).
void rgb_to_hls(double r, double g, double b, double& h, double& l, double& s) {
    double maxc = std::max(r, std::max(g, b));
    double minc = std::min(r, std::min(g, b));
    double summ = maxc + minc;
    double rang = maxc - minc;
    l = summ / 2.0;
    if (minc == maxc) {
        h = 0.0; s = 0.0;
        return;
    }
    if (l <= 0.5) s = rang / summ;
    else s = rang / (2.0 - summ);
    double vr = (maxc - r) / rang;
    double v;
    if (g == maxc) v = vr + (b - r) / rang;
    else if (b == maxc) v = 2.0 + vr;
    else v = 4.0 + (r - g) / rang;
    v /= 6.0;
    if (v < 0.0) v += 1.0;
    h = v;
}

// Python Palette.match parity (BT.601 perceptual distance, integer >> 8).
int palette_match(const std::array<std::array<int, 3>, 16>& palette, int r1, int g1, int b1) {
    int best = 0;
    double best_d = 1e300;
    for (int i = 0; i < 16; ++i) {
        int r2 = palette[i][0], g2 = palette[i][1], b2 = palette[i][2];
        int red_mean = (r1 + r2) / 2;
        int red = r1 - r2, green = g1 - g2, blue = b1 - b2;
        double term_r = ((512.0 + red_mean) * (double)red * red) / 256.0;
        double term_b = ((767.0 - red_mean) * (double)blue * blue) / 256.0;
        double d = std::sqrt(term_r + 4.0 * green * green + term_b);
        if (d < best_d) { best_d = d; best = i; }
    }
    return best;
}

// Python round() = round-half-to-even (banker's).
int round_half_even(double x) { return static_cast<int>(std::nearbyint(x)); }

Color rgb_to_charcoal(uint8_t r, uint8_t g, uint8_t b) {
    double h, l, s;
    rgb_to_hls(r / 255.0, g / 255.0, b / 255.0, h, l, s);
    if (s < 0.15) {
        int gray = round_half_even(l * 25.0);
        int n = (gray == 0) ? 16 : (gray == 25 ? 231 : 231 + gray);
        return Color::charcoal(static_cast<uint8_t>(n));
    }
    auto six = [](int v) {
        double d = (v < 95) ? v / 95.0 : 1.0 + (v - 95) / 40.0;
        return round_half_even(d);
    };
    int n = 16 + 36 * six(r) + 6 * six(g) + six(b);
    return Color::charcoal(static_cast<uint8_t>(n));
}
} // namespace

void Color::charcoal_rgb(int index, int& r, int& g, int& b) { eight_bit_triplet(index, r, g, b); }

ColorTriplet parse_rgb_hex(const std::string& hex_color) {
    // Python: assert len(hex_color) == 6, "must be 6 characters";
    // int(hex_color[i:i+2], 16) — bad digits raise the int() ValueError.
    if (hex_color.size() != 6)
        throw std::invalid_argument("must be 6 characters");
    auto byte = [&hex_color](size_t i) -> uint8_t {
        unsigned v = 0;
        for (size_t k = 0; k < 2; ++k) {
            const char c = hex_color[i + k];
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
            else
                throw std::invalid_argument("invalid literal for int() with "
                                            "base 16: '" + hex_color.substr(i, 2) + "'");
            v = v * 16 + static_cast<unsigned>(d);
        }
        return static_cast<uint8_t>(v);
    };
    return ColorTriplet{byte(0), byte(2), byte(4)};
}

Color downgrade_color(const Color& c, ColorSystem system) {
    // Python: `if self.type in (ColorType.DEFAULT, system): return self`,
    // then EIGHT_BIT-from-truecolor, STANDARD-from-truecolor-or-eightbit,
    // WINDOWS branches, else `return self`. (ColorType/ColorSystem are
    // IntEnums compared by value: STANDARD=1, EIGHT_BIT=2, TRUECOLOR=3.)
    if (c.type == Color::Type::Default) return c;
    const bool same_system =
        (c.type == Color::Type::Standard && system == ColorSystem::Standard) ||
        (c.type == Color::Type::Charcoal && system == ColorSystem::EightBit) ||
        (c.type == Color::Type::Rgb && system == ColorSystem::Truecolor);
    if (same_system) return c;
    // Standard colors are renderable in every system -> self.
    if (c.type == Color::Type::Standard) return c;
    if (system == ColorSystem::Truecolor) return c; // everything fits
    if (system == ColorSystem::EightBit && c.type == Color::Type::Rgb)
        return rgb_to_charcoal(c.r, c.g, c.b);
    if (system == ColorSystem::Standard) {
        int r, g, b;
        if (c.type == Color::Type::Rgb) {
            r = c.r; g = c.g; b = c.b;
        } else {  // Charcoal: EIGHT_BIT_PALETTE[number]
            eight_bit_triplet(c.ansi, r, g, b);
        }
        int n = palette_match(kStandardPalette, r, g, b);
        // Standard number 0-7 -> SGR 30-37; 8-15 -> 90-97.
        return Color::from_ansi(static_cast<uint8_t>(n < 8 ? 30 + n : 90 + n));
    }
    if (system == ColorSystem::Windows) {
        if (c.type == Color::Type::Windows) return c;
        // Python: EIGHT_BIT number < 16 maps 1:1; otherwise the source
        // triplet (RGB direct or EIGHT_BIT_PALETTE[number]) is matched
        // against WINDOWS_PALETTE.
        int r, g, b;
        if (c.type == Color::Type::Rgb) {
            r = c.r; g = c.g; b = c.b;
        } else {  // Charcoal
            if (c.ansi < 16) {
                Color w;
                w.type = Color::Type::Windows;
                w.ansi = c.ansi;
                return w;
            }
            eight_bit_triplet(c.ansi, r, g, b);
        }
        Color w;
        w.type = Color::Type::Windows;
        w.ansi = static_cast<uint8_t>(windows_palette().match(r, g, b));
        return w;
    }
    return c;
}

// Python Color.get_ansi_codes(foreground) as one SGR fragment.
inline std::string color_sgr(const Color& c, bool foreground) {
    switch (c.type) {
    case Color::Type::Default:
        return foreground ? "39" : "49";
    case Color::Type::Standard:
        return std::to_string(foreground ? c.ansi : c.ansi + 10);
    case Color::Type::Windows:
        // Same SGR math as the standard 0-15 range (ansi = palette index).
        return std::to_string(
            foreground ? (c.ansi < 8 ? 30 + c.ansi : 90 + (c.ansi - 8))
                       : (c.ansi < 8 ? 40 + c.ansi : 100 + (c.ansi - 8)));
    case Color::Type::Charcoal:
        return std::string(foreground ? "38;5;" : "48;5;") + std::to_string(c.ansi);
    case Color::Type::Rgb:
    default:
        return std::string(foreground ? "38;2;" : "48;2;") + std::to_string(c.r) +
               ";" + std::to_string(c.g) + ";" + std::to_string(c.b);
    }
}

// Python Style._make_ansi_codes: attributes first (bit order 0..12, only
// set-and-explicit), then color, then background.
std::string style_sgr(const Style& s, ColorSystem system, bool strip_color) {
    struct Attr { bool value; bool explicit_set; const char* code; };
    const Attr attrs[] = {
        {s.bold, (s.explicit_bits & 0x0001) != 0, "1"},
        {s.dim, (s.explicit_bits & 0x0002) != 0, "2"},
        {s.italic, (s.explicit_bits & 0x0004) != 0, "3"},
        {s.underline, (s.explicit_bits & 0x0008) != 0, "4"},
        {s.blink, (s.explicit_bits & 0x0040) != 0, "5"},
        {s.blink2, (s.explicit_bits & 0x0080) != 0, "6"},
        {s.reverse, (s.explicit_bits & 0x0010) != 0, "7"},
        {s.conceal, (s.explicit_bits & 0x0100) != 0, "8"},
        {s.strike, (s.explicit_bits & 0x0020) != 0, "9"},
        {s.underline2, (s.explicit_bits & 0x0200) != 0, "21"},
        {s.frame, (s.explicit_bits & 0x0400) != 0, "51"},
        {s.encircle, (s.explicit_bits & 0x0800) != 0, "52"},
        {s.overline, (s.explicit_bits & 0x1000) != 0, "53"},
    };
    std::string parts;
    auto append = [&parts](const std::string& p) {
        if (!parts.empty()) parts += ';';
        parts += p;
    };
    for (const auto& a : attrs)
        if (a.value && a.explicit_set) append(a.code);
    if (!strip_color) {
        if (s.color.type != Color::Type::None)
            append(color_sgr(downgrade_color(s.color, system), true));
        if (s.bg_color.type != Color::Type::None)
            append(color_sgr(downgrade_color(s.bg_color, system), false));
    }
    if (parts.empty()) return "";
    return "\x1b[" + parts + "m";
}

namespace {
// Python Style.render link wrap: OSC 8 with a per-instance id.
inline std::string link_osc_begin(const Style& s) {
    return "\x1b]8;id=" + std::to_string(s.link_id) + ";" + s.link + "\x1b\\";
}
inline const char* link_osc_end() { return "\x1b]8;;\x1b\\"; }

// True when the style emits anything for the active color system.
// strip_color mirrors NO_COLOR (attributes keep, colors go); a null color
// system strips everything including links, so Console never calls this.
bool has_style(const Style& s, ColorSystem system, bool strip_color) {
    return !style_sgr(s, system, strip_color).empty() || !s.link.empty();
}

std::string repeat_utf8_core(std::string_view glyph, size_t count) {
    std::string res;
    res.reserve(glyph.size() * count);
    for (size_t i = 0; i < count; ++i) res.append(glyph);
    return res;
}
} // namespace

namespace {
// Crop sv to at most `take` cells (never splitting a codepoint); mirrors
// rich.cells.set_cell_size in the crop direction — a 2-cell character
// straddling the boundary becomes one trailing space (set_cell_size /
// Segment._split_cells semantics).
std::string crop_cells(std::string_view sv, size_t take) {
    std::string cut;
    if (take == 0) return cut;
    cut.reserve(sv.size());
    size_t cells = 0, i = 0;
    while (i < sv.size() && cells < take) {
        size_t j = i;
        char32_t cp = unicode::decode_utf8(sv, j);
        size_t w = static_cast<size_t>(unicode::get_character_cell_size(cp));
        if (cells + w > take) {
            if (w == 2 && cells + 1 == take) cut.push_back(' ');
            break;
        }
        cut.append(sv.substr(i, j - i));
        cells += w;
        i = j;
    }
    return cut;
}
} // namespace

// Port of rich.segment.Segment.split_and_crop_lines(segments, length,
// pad=False, include_new_lines=True), flattened into one stream:
// every '\n' becomes a standalone style=None segment and each line is
// cropped to `length` cells at cell boundaries (no padding).
std::vector<Segment> split_and_crop_lines(std::vector<Segment>&& segments, size_t length) {
    auto adjust = [&](const std::vector<Segment>& line) {
        std::vector<Segment> out;
        size_t line_length = 0;
        for (const auto& s : line) line_length += unicode::string_cell_len(s.text);
        if (line_length <= length) return std::vector<Segment>(line);
        size_t cur = 0;
        for (const auto& s : line) {
            size_t sl = unicode::string_cell_len(s.text);
            if (cur + sl < length) {
                out.push_back(s);
                cur += sl;
            } else {
                out.push_back({crop_cells(s.text, length - cur), s.style});
                break;
            }
        }
        return out;
    };
    std::vector<Segment> out;
    std::vector<Segment> line;
    for (auto& s : segments) {
        if (s.text.find('\n') == std::string::npos) {
            line.push_back(std::move(s));
            continue;
        }
        std::string_view sv(s.text);
        size_t start = 0;
        for (;;) {
            size_t nl = sv.find('\n', start);
            if (nl == std::string::npos) {
                if (start < sv.size()) line.push_back({std::string(sv.substr(start)), s.style});
                break;
            }
            if (nl > start) line.push_back({std::string(sv.substr(start, nl - start)), s.style});
            auto cropped = adjust(line);
            line.clear();
            out.insert(out.end(), std::make_move_iterator(cropped.begin()), std::make_move_iterator(cropped.end()));
            out.push_back({"\n", detail::kNoneStyle()});
            start = nl + 1;
        }
    }
    if (!line.empty()) {
        auto cropped = adjust(line);
        out.insert(out.end(), std::make_move_iterator(cropped.begin()), std::make_move_iterator(cropped.end()));
    }
    return out;
}

void Console::emit_segments(const std::vector<Segment>& segs) {
    // Python _render_buffer: auto-detected None color system (non-TTY or
    // dumb terminal) renders plain text — no SGR, no OSC 8 links; no_color
    // drops colors only (Segment.remove_color); otherwise full SGR downgraded
    // to the active color system.
    const auto cs = active_color_system();
    const bool strip_color = cs.has_value() && no_color();
    std::string out;
    for (const auto& s : segs) {
        const bool styled = cs.has_value() && has_style(s.style, *cs, strip_color);
        const bool linked =
            cs.has_value() && !s.style.link.empty() && !legacy_windows_;
        if (linked) out += link_osc_begin(s.style);
        if (styled) out += style_sgr(s.style, *cs, strip_color);
        out += s.text;
        if (styled) out += "\x1b[0m";
        if (linked) out += link_osc_end();

        if (options_.record && !capturing_) {
            record_buffer_ += s.text;
            record_segments_.push_back(s);
        }
    }
    if (capturing_) {
        // Python Capture: buffered output is neither written to the stream
        // nor recorded.
        capture_buffer_ += out;
    } else {
        os_ << out;
        os_.flush();
    }
}

bool Console::is_dumb_terminal() const {
    // Python Console.is_dumb_terminal: exactly TERM == "dumb".
    const char* term = std::getenv("TERM");
    return term != nullptr && std::string_view(term) == "dumb";
}

void Console::begin_capture() {
    capturing_ = true;
    capture_buffer_.clear();
}

std::string Console::end_capture() {
    capturing_ = false;
    return std::exchange(capture_buffer_, std::string{});
}

Capture Console::capture() {
    return Capture(*this);
}

Capture::~Capture() {
    if (console_ && !ended_) {
        result_ = console_->end_capture();
        ended_ = true;
    }
}

std::string Capture::get() const {
    if (!ended_) {
        // End the capture on first read (Python raises CaptureError before
        // exit; C++ ends it here so get() is callable after the prints).
        result_ = console_ ? console_->end_capture() : std::string{};
        ended_ = true;
    }
    return result_;
}

namespace {
// Console.pager content stripping: SGR in exactly the form style_sgr emits
// (ESC [ <digits/;> m), OSC-8 in exactly the form link_osc_begin/end emits
// (ESC ] 8 ; ... ESC \). Python strips the style/link metadata from segments
// before rendering; C++ strips the rendered sequences from the captured
// bytes (a literal ESC sequence inside user text would also be stripped —
// documented edge).
std::string strip_pager_sequences(const std::string& in, bool strip_sgr,
                                  bool strip_osc) {
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    while (i < in.size()) {
        if (in[i] == '\x1b' && i + 1 < in.size()) {
            size_t end = in.size();
            bool sgr = false;
            bool osc = false;
            if (in[i + 1] == '[') {
                size_t j = i + 2;
                while (j < in.size() &&
                       (std::isdigit(static_cast<unsigned char>(in[j])) ||
                        in[j] == ';'))
                    ++j;
                if (j < in.size() && in[j] == 'm') {
                    end = j + 1;
                    sgr = true;
                }
            } else if (in[i + 1] == ']' && i + 3 < in.size() &&
                       in[i + 2] == '8' && in[i + 3] == ';') {
                const size_t j = in.find("\x1b\\", i + 4);
                if (j != std::string::npos) {
                    end = j + 2;
                    osc = true;
                }
            }
            if (sgr || osc) {
                if (!((sgr && strip_sgr) || (osc && strip_osc)))
                    out.append(in, i, end - i);
                i = end;
                continue;
            }
        }
        out += in[i++];
    }
    return out;
}
}  // namespace

void pager::SystemPager::show(const std::string& content) {
    // Python SystemPager -> pydoc.pager: honors $PAGER, falls back to `more`;
    // pydoc's last resort when no pager works is plain stdout.
    const char* cmd = std::getenv("PAGER");
    if (cmd == nullptr || cmd[0] == '\0') cmd = "more";
#ifdef _WIN32
    FILE* p = _popen(cmd, "w");  // MSVC: _popen/_pclose (<process.h>)
#else
    FILE* p = popen(cmd, "w");
#endif
    if (p) {
        std::fwrite(content.data(), 1, content.size(), p);
#ifdef _WIN32
        _pclose(p);
#else
        pclose(p);
#endif
    } else {
        std::fputs(content.c_str(), stdout);
    }
}

pager::PagerContext::~PagerContext() {
    if (console_ && !ended_) {
        std::string content = console_->end_capture();
        if (!styles_)
            content = strip_pager_sequences(content, /*sgr=*/true,
                                            /*osc=*/true);
        else if (!links_)
            content = strip_pager_sequences(content, /*sgr=*/false,
                                            /*osc=*/true);
        // Divergence: Python skips show() when the scope exits via
        // exception; RAII cannot tell, so the content is always paged.
        (external_ ? *external_ : system_pager_).show(content);
        ended_ = true;
    }
}

pager::PagerContext Console::pager(pager::Pager* p, bool styles, bool links) {
    return pager::PagerContext(*this, p, styles, links);
}

ScreenContext::ScreenContext(Console& c, bool hide_cursor, std::string style)
    : console_(&c), screen_{{}, std::move(style), false},
      hide_cursor_(hide_cursor), changed_(false) {
    // Python ScreenContext.__enter__ -> set_alt_screen(True) + show_cursor.
    // The alt-screen bytes only reach a real terminal (and are recorded, like
    // any print — Console::control routes through emit; a dumb terminal
    // swallows them but the console's alt-screen flag is still set, matching
    // Python).
    changed_ = console_->set_alt_screen(true);
    if (changed_ && hide_cursor_)
        console_->control(Control::show_cursor(false));
}

ScreenContext::~ScreenContext() {
    if (console_ && changed_) {
        console_->set_alt_screen(false);
        if (hide_cursor_) console_->control(Control::show_cursor(true));
    }
}

void ScreenContext::update(std::vector<AnyRenderable> renderables,
                           std::optional<std::string> style) {
    if (console_) {
        if (!renderables.empty()) screen_.renderables = std::move(renderables);
        if (style.has_value()) screen_.style = std::move(*style);
        // Python: self.console.print(self.screen, end="") — the Screen
        // renderable carries no trailing newline, so a plain print matches.
        console_->print(AnyRenderable(screen_));
    }
}

ScreenContext Console::screen(bool hide_cursor, std::string style) {
    return ScreenContext(*this, hide_cursor, std::move(style));
}

namespace {
// Python rich.control.CONTROL_CODES_FORMAT — render one ControlCode.
std::string render_control_code(const ControlCode& c) {
    char buf[32];
    switch (c.type) {
        case ControlType::Bell: return "\x07";
        case ControlType::CarriageReturn: return "\r";
        case ControlType::Home: return "\x1b[H";
        case ControlType::Clear: return "\x1b[2J";
        case ControlType::ShowCursor: return "\x1b[?25h";
        case ControlType::HideCursor: return "\x1b[?25l";
        case ControlType::EnableAltScreen: return "\x1b[?1049h";
        case ControlType::DisableAltScreen: return "\x1b[?1049l";
        case ControlType::CursorUp:
            std::snprintf(buf, sizeof buf, "\x1b[%dA", c.param); return buf;
        case ControlType::CursorDown:
            std::snprintf(buf, sizeof buf, "\x1b[%dB", c.param); return buf;
        case ControlType::CursorForward:
            std::snprintf(buf, sizeof buf, "\x1b[%dC", c.param); return buf;
        case ControlType::CursorBackward:
            std::snprintf(buf, sizeof buf, "\x1b[%dD", c.param); return buf;
        case ControlType::CursorMoveToColumn:
            std::snprintf(buf, sizeof buf, "\x1b[%dG", c.param + 1); return buf;
        case ControlType::EraseInLine:
            std::snprintf(buf, sizeof buf, "\x1b[%dK", c.param); return buf;
        case ControlType::CursorMoveTo:
            std::snprintf(buf, sizeof buf, "\x1b[%d;%dH", c.param2 + 1, c.param + 1);
            return buf;
        case ControlType::SetWindowTitle:
            return std::string("\x1b]0;") + c.title + "\x07";
    }
    return "";
}
} // namespace

Control::Control(std::vector<ControlCode> codes) {
    for (const auto& c : codes) text_ += render_control_code(c);
}
Control Control::bell() { return Control({{ControlType::Bell}}); }
Control Control::home() { return Control({{ControlType::Home}}); }
Control Control::move(int x, int y) {
    std::vector<ControlCode> codes;
    if (x) codes.push_back({x > 0 ? ControlType::CursorForward : ControlType::CursorBackward, std::abs(x)});
    if (y) codes.push_back({y > 0 ? ControlType::CursorDown : ControlType::CursorUp, std::abs(y)});
    return Control(std::move(codes));
}
Control Control::move_to_column(int x, int y) {
    if (y)
        return Control({{ControlType::CursorMoveToColumn, x},
                        {y > 0 ? ControlType::CursorDown : ControlType::CursorUp, std::abs(y)}});
    return Control({{ControlType::CursorMoveToColumn, x}});
}
Control Control::move_to(int x, int y) {
    return Control({{ControlType::CursorMoveTo, x, y}});
}
Control Control::clear() { return Control({{ControlType::Clear}}); }
Control Control::show_cursor(bool show) {
    return Control({{show ? ControlType::ShowCursor : ControlType::HideCursor}});
}
Control Control::alt_screen(bool enable) {
    if (enable) return Control({{ControlType::EnableAltScreen}, {ControlType::Home}});
    return Control({{ControlType::DisableAltScreen}});
}
Control Control::title(std::string title) {
    ControlCode c{ControlType::SetWindowTitle};
    c.title = std::move(title);
    return Control({c});
}
Control Control::restore_cursor(size_t height) {
    // Python LiveRender.restore_cursor: shape None -> empty Control; else
    // \r + (CURSOR_UP 1, ERASE_IN_LINE 2) repeated `height` times.
    if (height == 0) return Control();
    std::vector<ControlCode> codes;
    codes.push_back(ControlCode{ControlType::CarriageReturn});
    for (size_t i = 0; i < height; ++i) {
        codes.push_back(ControlCode{ControlType::CursorUp, 1});
        codes.push_back(ControlCode{ControlType::EraseInLine, 2});
    }
    return Control(std::move(codes));
}
Control Control::position_cursor(size_t height) {
    // Python LiveRender.position_cursor: CARRIAGE_RETURN, ERASE_IN_LINE 2,
    // then (CURSOR_UP 1, ERASE_IN_LINE 2) repeated (height - 1) times.
    // height == 0 is not called (callers guard on last_render_height > 0).
    std::vector<ControlCode> codes;
    codes.push_back(ControlCode{ControlType::CarriageReturn});
    codes.push_back(ControlCode{ControlType::EraseInLine, 2});
    for (size_t i = 1; i < height; ++i) {
        codes.push_back(ControlCode{ControlType::CursorUp, 1});
        codes.push_back(ControlCode{ControlType::EraseInLine, 2});
    }
    return Control(std::move(codes));
}

void Console::control(const Control& c) {
    // Python Console.control: guard on is_dumb_terminal only (a non-terminal
    // file still receives the codes); the segment renders style-None, so
    // emit_segments writes the raw bytes, records, and captures it.
    if (is_dumb_terminal() || c.empty()) return;
    emit_segments({{c.str(), detail::kNoneStyle()}});
}

std::string strip_control_codes(std::string_view text) {
    // Python rich.control.strip_control_codes: drop bytes 7,8,11,12,13.
    std::string out;
    out.reserve(text.size());
    for (char c : text)
        if (c != 7 && c != 8 && c != 11 && c != 12 && c != 13) out.push_back(c);
    return out;
}
std::string escape_control_codes(std::string_view text) {
    // Python rich.control.escape_control_codes: 7->\a 8->\b 11->\v 12->\f 13->\r.
    std::string out;
    out.reserve(text.size() * 2);
    for (char c : text) {
        switch (c) {
            case 7: out += "\\a"; break;
            case 8: out += "\\b"; break;
            case 11: out += "\\v"; break;
            case 12: out += "\\f"; break;
            case 13: out += "\\r"; break;
            default: out.push_back(c);
        }
    }
    return out;
}

void Console::print(const AnyRenderable& ar) {
    init_terminal();
    size_t active_w = (options_.width > 0) ? options_.width : detect_terminal_width();
    // height stays 0 (= unset), mirroring Python options.height=None on plain print.
    // Layouts query Console::height() instead.
    Options opt{.width = active_w};
    // Python print(): renderables pass through _collect_renderables, which
    // joins Text objects via Text(" ").join — re-adding each truthy base
    // style as a full-range span (justify and overflow are not part of the
    // joined view). Other renderables render unchanged. Segments then pass
    // through Segment.split_and_crop_lines(width, pad=False); each '\n'
    // becomes a standalone style=None segment, over-wide lines crop at cell
    // boundaries. (Renderables carry their own trailing newline, cf. Text
    // end="\n".)
    // Python print(): the collected renderable list then passes through each
    // render hook in push order (render_hooks = self._render_hooks[:] —
    // snapshot taken at call time), and every surviving renderable is
    // rendered (a hook may replace, duplicate, or drop renderables).
    auto renderables = std::vector<AnyRenderable>{ar};
    for (const auto& hook : render_hooks_)
        renderables = hook->process_renderables(renderables);
    for (const auto& r : renderables) {
        auto segments = r.print_render(*this, opt);
        auto out = split_and_crop_lines(std::move(segments), active_w);
        emit_segments(out);
    }
}

void Console::push_render_hook(std::shared_ptr<RenderHook> hook) {
    render_hooks_.push_back(std::move(hook));
}

void Console::pop_render_hook() {
    // Python list.pop() raises IndexError on an empty stack.
    if (render_hooks_.empty())
        throw std::out_of_range("pop_render_hook: no render hooks");
    render_hooks_.pop_back();
}

bool Console::set_alt_screen(bool enable) {
    // Python: is_terminal and not legacy_windows -> control(alt_screen),
    // flag set, changed=True — even when the dumb-terminal guard inside
    // control() swallows the bytes.
    if (!is_terminal() || legacy_windows()) return false;
    control(Control::alt_screen(enable));
    is_alt_screen_ = enable;
    return true;
}

bool Console::set_live(live::Live& live) {
    live_stack_.push_back(&live);
    return live_stack_.size() == 1;
}

void Console::clear_live() {
    if (live_stack_.empty()) throw std::out_of_range("clear_live: no live");
    live_stack_.pop_back();
}

bool Console::set_window_title(const std::string& title) {
    if (!is_terminal()) return false;
    control(Control::title(title));
    return true;
}

void Console::update_screen(const AnyRenderable& renderable,
                            std::optional<Region> region,
                            const std::optional<Options>& options) {
    // Python errors.NoAltScreen.
    if (!is_alt_screen_)
        throw NoAltScreen("Alt screen must be enabled to call update_screen");
    Options ro;
    if (options) {
        ro = *options;
    } else {
        ro.width = (options_.width > 0) ? options_.width : detect_terminal_width();
        ro.height = options_.height;
    }
    int x = 0, y = 0;
    if (!region) {
        // Python: update_dimensions(max_width, height or self.height).
        if (ro.height == 0)
            ro.height = options_.height > 0 ? options_.height : 25;
    } else {
        x = region->x;
        y = region->y;
        ro.width = static_cast<size_t>(region->width);
        ro.height = static_cast<size_t>(region->height);
    }
    // Python render_lines defaults: pad=True, new_lines=False.
    auto lines = render_lines({renderable}, ro, nullptr, /*pad=*/true);
    update_screen_lines(lines, x, y);
}

void Console::update_screen_lines(const std::vector<std::vector<Segment>>& lines,
                                  int x, int y) {
    if (!is_alt_screen_)
        throw NoAltScreen("Alt screen must be enabled to call update_screen");
    ScreenUpdate su{lines, x, y};
    // Python: segments = self.render(screen_update); _buffer.extend(segments);
    // _check_buffer() — C++ emit_segments is the same write+record path.
    Options ro{.width = (options_.width > 0) ? options_.width
                                            : detect_terminal_width()};
    emit_segments(render_item(su, *this, ro));
}

namespace {
// Split a flat segment stream into physical lines at '\n'.
std::vector<std::vector<Segment>> split_physical_lines(std::vector<Segment> segs) {
    std::vector<std::vector<Segment>> lines;
    std::vector<Segment> cur;
    for (auto& s : segs) {
        size_t i = 0;
        while (i < s.text.size()) {
            const size_t nl = s.text.find('\n', i);
            if (nl == std::string::npos) {
                cur.push_back({s.text.substr(i), s.style});
                break;
            }
            if (nl > i) cur.push_back({s.text.substr(i, nl - i), s.style});
            lines.push_back(std::move(cur));
            cur.clear();
            i = nl + 1;
        }
    }
    lines.push_back(std::move(cur));
    return lines;
}

// Table overflow="fold": wrap a physical line at <= N cells, cutting at
// cell boundaries (never splitting a codepoint).
std::vector<std::vector<Segment>> fold_line(const std::vector<Segment>& line, size_t N) {
    std::vector<std::vector<Segment>> out;
    std::vector<Segment> cur;
    size_t cells = 0;
    auto flush = [&] {
        out.push_back(std::move(cur));
        cur.clear();
        cells = 0;
    };
    for (const auto& s : line) {
        size_t i = 0;
        while (i < s.text.size()) {
            if (cells >= N) flush();
            std::string cut = crop_cells(s.text.substr(i), N - cells);
            if (cut.empty()) {
                ++i;  // zero-width glyph at a boundary: drop
                continue;
            }
            cur.push_back({cut, s.style});
            cells += unicode::string_cell_len(cut);
            i += cut.size();
        }
    }
    flush();
    return out;
}
} // namespace

// Python Console.log composes the time/message/path row (LogRender) as a
// renderable, passes it through the render-hook snapshot, and renders each
// survivor with the console options (no split_and_crop — the log table
// manages its own width). The row is captured fully composed so a hook can
// replace, duplicate, or drop it.
struct LogRow {
    std::vector<std::vector<Segment>> physical;  // physical message lines
    std::string time_str;
    bool omit_time{false};
    std::string level_str;  // ljust(level_width); empty = column hidden
    Style level_style;
    std::string path_str;  // includes ":line"
    Style time_style;
    Style path_style;
    size_t W{0};
    size_t N{0};
    size_t tcol{0};
    size_t lcol{0};
    size_t pcol{0};
};
inline std::vector<Segment> render_item(const LogRow& row, const Console& con,
                                        const Options& /*opt*/) {
    (void)con;
    // Table.grid(padding=(0,1)) layout, one grid row per physical message
    // line: [time cell][1][level cell][1][message cell (fold, padded to
    // N)][1][path cell].
    // The time cell's trailing pad space is part of the (styled) time cell;
    // the message pad and the pre-path separator are unstyled.
    std::vector<Segment> flat;
    for (size_t li = 0; li < row.physical.size(); ++li) {
        const auto folded = fold_line(row.physical[li], row.N);
        for (size_t fi = 0; fi < folded.size(); ++fi) {
            const bool first_line = (li == 0 && fi == 0);
            if (!row.time_str.empty()) {
                flat.push_back({first_line && !row.omit_time ? row.time_str
                                                             : std::string(row.tcol, ' '),
                                row.time_style});
                flat.push_back({std::string(" "), row.time_style});
            }
            if (!row.level_str.empty()) {
                flat.push_back({first_line ? row.level_str
                                           : std::string(row.lcol, ' '),
                                row.level_style});
                flat.push_back({std::string(" "), row.level_style});
            }
            size_t cells = 0;
            for (const auto& s : folded[fi])
                cells += unicode::string_cell_len(s.text);
            for (const auto& s : folded[fi]) flat.push_back(s);
            if (cells < row.N) flat.push_back({std::string(row.N - cells, ' '), Style{}});
            if (!row.path_str.empty()) {
                flat.push_back({std::string(" "), Style{}});
                flat.push_back(Segment{
                    first_line ? std::string(row.path_str) : std::string(row.pcol, ' '),
                    first_line ? row.path_style : Style{}});
            }
            // Python Table rows end with a '\n' (same as print's trailing
            // newline) — one per physical line, no inter-line extra.
            flat.push_back({std::string("\n"), Style{}});
        }
    }
    return flat;
}
inline std::pair<size_t, size_t> measure_item(const LogRow& row, const Console&,
                                              const Options&) {
    return {row.W, row.physical.size()};
}

void Console::log(std::initializer_list<std::string_view> objects, LogOptions opts) {
    init_terminal();
    const size_t W = (options_.width > 0) ? options_.width : detect_terminal_width();

    // Python: no objects -> (NewLine(),) — a bare "\n" renderable. With
    // objects, the message Text is joined with sep and Text.render appends
    // end ("\n" — the log default) after the text, so the message segment
    // stream always ends with a newline; the table cell render (render_lines,
    // include_new_lines=False) then drops exactly one trailing empty line.
    std::vector<Segment> msg_segs;
    if (objects.empty()) {
        msg_segs.push_back({std::string("\n"), Style{}});
    } else {
        bool first = true;
        for (std::string_view obj : objects) {
            if (!first) msg_segs.push_back({std::string(" "), Style{}});
            auto parsed = parse_markup(obj);
            msg_segs.insert(msg_segs.end(), parsed.begin(), parsed.end());
            first = false;
        }
        msg_segs.push_back({std::string("\n"), Style{}});
    }

    std::string time_str;
    if (opts.show_time) {
        std::tm tm_now{};
        if (opts.time.has_value()) {
            tm_now = *opts.time;
        } else {
            const std::time_t now = std::time(nullptr);
#ifdef _WIN32
            localtime_s(&tm_now, &now);
#else
            localtime_r(&now, &tm_now);
#endif
        }
        char buf[64];
        std::strftime(buf, sizeof buf, opts.time_format.c_str(), &tm_now);
        time_str = std::string(buf);
    }
    const bool omit = opts.show_time && opts.omit_repeated_times &&
                      !time_str.empty() && last_log_time_ == time_str;
    if (opts.show_time) last_log_time_ = time_str;

    const size_t tcol = opts.show_time ? time_str.size() : 0;
    std::string level_str;
    Style level_style;
    if (opts.show_level) {
        level_str = opts.level;
        while (level_str.size() < static_cast<size_t>(opts.level_width))
            level_str.push_back(' ');
        // Cell style (theme level_style) over column style log.level — the
        // right operand wins conflicts (Python column+cell merge).
        level_style = get_style("log.level") + get_style(opts.level_style);
    }
    const size_t lcol = opts.show_level ? level_str.size() : 0;
    std::string path_str;
    if (opts.show_path && !opts.path.empty()) {
        path_str = opts.path;
        if (opts.line_no > 0) path_str += ":" + std::to_string(opts.line_no);
    }
    const size_t pcol = path_str.size();
    size_t N = W;
    if (opts.show_time) N -= tcol + 1;  // time cell + its styled pad space
    if (opts.show_level) N -= lcol + 1;  // level cell + its styled pad space
    if (!path_str.empty()) N -= pcol + 1;
    if (N > W) N = W;

    const auto physical_msg = split_physical_lines(std::move(msg_segs));
    // Python log(log_locals=True): render_scope(locals, title="[i]locals") is
    // appended after the message renderables in the message column — render
    // it at the message column width (N). Both passes go through the log's
    // render_lines, which drops a trailing empty line (include_new_lines
    // semantics), so strip it here.
    std::vector<std::vector<Segment>> physical = physical_msg;
    if (!physical.empty() && physical.back().empty()) physical.pop_back();
    if (!opts.locals.empty()) {
        auto lsegs = opts.locals.render(*this, Options{.width = N});
        auto llines = split_physical_lines(std::move(lsegs));
        if (!llines.empty() && llines.back().empty()) llines.pop_back();
        physical.insert(physical.end(), llines.begin(), llines.end());
    }
    const Style time_style = get_style("log.time");
    const Style path_style = get_style("log.path");

    // Python: renderables = [self._log_render(...)] passes through the
    // render-hook snapshot (push order), then every surviving renderable is
    // rendered with the console options (no split_and_crop — the log table
    // already fits W).
    LogRow row;
    row.physical = physical;
    row.time_str = time_str;
    row.omit_time = omit;
    row.level_str = level_str;
    row.level_style = level_style;
    row.path_str = path_str;
    row.time_style = time_style;
    row.path_style = path_style;
    row.W = W;
    row.N = N;
    row.tcol = tcol;
    row.lcol = lcol;
    row.pcol = pcol;
    auto renderables = std::vector<AnyRenderable>{AnyRenderable(row)};
    for (const auto& hook : render_hooks_)
        renderables = hook->process_renderables(renderables);
    Options ropt{.width = W};
    for (const auto& r : renderables)
        emit_segments(r.render(*this, ropt));
}

void Console::log(const AnyRenderable& object, LogOptions opts) {
    // Renderable message variant of the markup-string overload: identical
    // time/path column logic; the message column is filled by rendering the
    // renderable at the available message width (N), with the trailing
    // newline dropped like the string path (render_lines include_new_lines
    // semantics).
    init_terminal();
    const size_t W = (options_.width > 0) ? options_.width : detect_terminal_width();

    std::string time_str;
    if (opts.show_time) {
        std::tm tm_now{};
        if (opts.time.has_value()) {
            tm_now = *opts.time;
        } else {
            const std::time_t now = std::time(nullptr);
#ifdef _WIN32
            localtime_s(&tm_now, &now);
#else
            localtime_r(&now, &tm_now);
#endif
        }
        char buf[64];
        std::strftime(buf, sizeof buf, opts.time_format.c_str(), &tm_now);
        time_str = std::string(buf);
    }
    const bool omit = opts.show_time && opts.omit_repeated_times &&
                      !time_str.empty() && last_log_time_ == time_str;
    if (opts.show_time) last_log_time_ = time_str;

    const size_t tcol = opts.show_time ? time_str.size() : 0;
    std::string level_str;
    Style level_style;
    if (opts.show_level) {
        level_str = opts.level;
        while (level_str.size() < static_cast<size_t>(opts.level_width))
            level_str.push_back(' ');
        // Cell style (theme level_style) over column style log.level — the
        // right operand wins conflicts (Python column+cell merge).
        level_style = get_style("log.level") + get_style(opts.level_style);
    }
    const size_t lcol = opts.show_level ? level_str.size() : 0;
    std::string path_str;
    if (opts.show_path && !opts.path.empty()) {
        path_str = opts.path;
        if (opts.line_no > 0) path_str += ":" + std::to_string(opts.line_no);
    }
    const size_t pcol = path_str.size();
    size_t N = W;
    if (opts.show_time) N -= tcol + 1;
    if (opts.show_level) N -= lcol + 1;
    if (!path_str.empty()) N -= pcol + 1;
    if (N > W) N = W;

    auto msg_segs = object.render(*this, Options{.width = N});
    auto physical = split_physical_lines(std::move(msg_segs));
    if (!physical.empty() && physical.back().empty()) physical.pop_back();
    if (!opts.locals.empty()) {
        auto lsegs = opts.locals.render(*this, Options{.width = N});
        auto llines = split_physical_lines(std::move(lsegs));
        if (!llines.empty() && llines.back().empty()) llines.pop_back();
        physical.insert(physical.end(), llines.begin(), llines.end());
    }

    const Style time_style = get_style("log.time");
    const Style path_style = get_style("log.path");

    LogRow row;
    row.physical = physical;
    row.time_str = time_str;
    row.omit_time = omit;
    row.level_str = level_str;
    row.level_style = level_style;
    row.path_str = path_str;
    row.time_style = time_style;
    row.path_style = path_style;
    row.W = W;
    row.N = N;
    row.tcol = tcol;
    row.lcol = lcol;
    row.pcol = pcol;
    auto renderables = std::vector<AnyRenderable>{AnyRenderable(row)};
    for (const auto& hook : render_hooks_)
        renderables = hook->process_renderables(renderables);
    Options ropt{.width = W};
    for (const auto& r : renderables)
        emit_segments(r.render(*this, ropt));
}

std::string Console::input(std::string_view prompt, bool markup, bool password,
                           bool* eof_out) {
    init_terminal();
    if (!prompt.empty()) {
        // Python: self.print(prompt, markup=markup, emoji=emoji, end="") —
        // recorded like any print, but without the trailing newline.
        auto segs = markup ? parse_markup(prompt)
                           : std::vector<Segment>{{std::string(prompt), Style{}}};
        emit_segments(segs);
        os_.flush();
    }
    std::string line;
    auto read_line = [&line]() {
        line.clear();
        std::getline(std::cin, line);
    };
    if (password) {
#ifdef _WIN32
        HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        const bool can_hide =
            hIn != INVALID_HANDLE_VALUE && GetConsoleMode(hIn, &mode) &&
            SetConsoleMode(hIn, mode & ~ENABLE_ECHO_ON);
        if (can_hide) read_line();
        if (can_hide) SetConsoleMode(hIn, mode);
        if (!can_hide) read_line();
#else
        termios saved{};
        const bool can_hide = tcgetattr(STDIN_FILENO, &saved) == 0;
        if (can_hide) {
            termios no_echo = saved;
            no_echo.c_lflag &= static_cast<tcflag_t>(~ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &no_echo);
            read_line();
            tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        } else {
            read_line();
        }
#endif
    } else {
        read_line();
    }
    // EOF with no data: Python input() raises EOFError — report via out
    // param. A partial line before EOF is still returned (Python does too).
    if (eof_out != nullptr)
        *eof_out = line.empty() && (std::cin.eof() || std::cin.fail());
    // A '\r' from CRLF piped input is not part of the line.
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

void Console::print(std::string_view markup_text) {
    print(AnyRenderable(StyledText{std::string(markup_text)}));
}

void Console::rule(std::string_view title) {
    size_t w = (options_.width > 0) ? options_.width : detect_terminal_width();
    print(AnyRenderable(Rule{std::string(title), w}));
}

void Console::out(std::string_view text, const char* end) {
    // Python out(): print(..., no_wrap=True, overflow="ignore",
    // crop=False) — the renderable emits per-line pieces and style-None
    // newlines itself, and print's crop=False path skips
    // split_and_crop_lines entirely (no wrap, no crop, no rstrip).
    init_terminal();
    size_t active_w = (options_.width > 0) ? options_.width : detect_terminal_width();
    Options opt{.width = active_w};
    auto renderables = std::vector<AnyRenderable>{
        AnyRenderable(OutText{std::string(text), std::string(end)})};
    for (const auto& hook : render_hooks_)
        renderables = hook->process_renderables(renderables);
    for (const auto& r : renderables)
        emit_segments(r.print_render(*this, opt));
}

void Console::line(size_t count) {
    print(AnyRenderable(NewLine{count}));
}

void Console::print_json(std::string_view json_str) {
    // Python: JSON(json_str, indent=2) then print — JSON is not str/Text, so
    // no end newline is joined by print.
    print(json_view::json(json_str));
}

namespace {
// Python save_*: open(path, "w", encoding="utf-8") — text-mode write
// translates '\n' to os.linesep on Windows; the content here is already
// plain (export_text) and consumers read it back with universal newlines, so
// a binary write is byte-equivalent for the round-trip.
void write_utf8_file(const std::string& path, const std::string& content) {
    std::ofstream f(path, std::ios::binary);
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
}
} // namespace

void Console::save_text(const std::string& path, bool clear) {
    write_utf8_file(path, export_text());
    if (clear) {
        record_buffer_.clear();
        record_segments_.clear();
    }
}

void Console::save_html(const std::string& path, bool clear,
                        const terminal_theme::TerminalTheme* theme,
                        const std::string& code_format, bool inline_styles) {
    write_utf8_file(path, export_html(inline_styles, theme, clear, code_format));
}

void Console::save_svg(const std::string& path, bool clear,
                       const std::string& title,
                       const terminal_theme::TerminalTheme* theme,
                       const std::string& code_format,
                       double font_aspect_ratio, const std::string& unique_id) {
    write_utf8_file(path,
                    export_svg(title, unique_id, theme, clear,
                               font_aspect_ratio, code_format));
}

StatusContext::StatusContext(std::string description, Console& con,
                             const char* spinner, double speed) {
    // Python: Status = Live(Spinner(...), transient=True). A transient Live
    // renders nothing on a non-interactive console, so the animation only
    // starts for interactive consoles (record/file consoles stay silent).
    if (con.is_interactive()) {
        status_ = std::make_shared<status::Status>(std::move(description),
                                                   spinner, speed);
        status_->start(con);
    }
}

StatusContext::~StatusContext() {
    if (status_) status_->stop();
}

StatusContext& StatusContext::operator=(StatusContext&& o) noexcept {
    if (this != &o) {
        if (status_) status_->stop();
        status_ = std::move(o.status_);
    }
    return *this;
}

StatusContext Console::status(std::string description, const char* spinner,
                              double speed) {
    return StatusContext(std::move(description), *this, spinner, speed);
}

void Console::reconfigure(ConsoleOptions options) {
    options_ = options;
    legacy_windows_ = options_.legacy_windows
                          ? *options_.legacy_windows
                          : detail_detect_legacy_windows();
    // Mirror the ctor's env fallback for an unset width/height.
    if (options_.width == 0) {
        if (const std::optional<size_t> c = detail::env_size("COLUMNS"))
            options_.width = *c - (legacy_windows_ ? 1 : 0);
    }
    if (options_.height == 0) {
        if (const std::optional<size_t> l = detail::env_size("LINES"))
            options_.height = *l;
    }
}

bool Console::is_terminal() const {
    if (options_.force_terminal.has_value()) return *options_.force_terminal;
    if (&os_ == &std::cout || &os_ == &std::cerr) {
#ifdef _WIN32
        int fd = (&os_ == &std::cout) ? _fileno(stdout) : _fileno(stderr);
        return _isatty(fd) != 0;
#else
        int fd = (&os_ == &std::cout) ? fileno(stdout) : fileno(stderr);
        return isatty(fd) != 0;
#endif
    }
    // ostringstream / file streams: not a terminal (Python file.isatty()).
    return false;
}

bool Console::is_interactive() const {
    // Python Console ctor: is_interactive = is_terminal and not
    // is_dumb_terminal (force_interactive unset). is_terminal already
    // folds in force_terminal / isatty — a forced-terminal file console IS
    // interactive (verified: Live renders in place for it).
    return is_terminal() && !is_dumb_terminal();
}

size_t Console::active_width() const noexcept {
    return options_.width > 0 ? options_.width : detect_terminal_width();
}

std::optional<ColorSystem> Console::active_color_system() const {
    if (options_.color_system.has_value()) return options_.color_system;
    // Python _detect_color_system.
    const auto term = []() {
        const char* t = std::getenv("TERM");
        return std::string(t ? t : "");
    }();
    if (!is_terminal()) return std::nullopt;
    {  // dumb terminal: TERM in ("dumb", "unknown")
        auto t = term;
        for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (t == "dumb" || t == "unknown") return std::nullopt;
    }
#ifdef _WIN32
    (void)term;
    // Win10+ consoles report truecolor via VT features; older ones fall back
    // to 8-bit. We enable VT processing on init, so truecolor is the match.
    return legacy_windows_ ? ColorSystem::Standard : ColorSystem::Truecolor;
#else
    const char* ct = std::getenv("COLORTERM");
    std::string color_term = ct ? ct : "";
    for (auto& c : color_term) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // strip()
    size_t b = color_term.find_first_not_of(" \t"), e = color_term.find_last_not_of(" \t");
    if (b != std::string::npos) color_term = color_term.substr(b, e - b + 1);
    else color_term.clear();
    if (color_term == "truecolor" || color_term == "24bit") return ColorSystem::Truecolor;
    // TERM rpartition("-") -> _TERM_COLORS.get(suffix, STANDARD)
    size_t hyphen = term.rfind('-');
    std::string colors = (hyphen == std::string::npos) ? "" : term.substr(hyphen + 1);
    if (colors == "256color" || colors == "kitty") return ColorSystem::EightBit;
    return ColorSystem::Standard;
#endif
}

bool Console::no_color() const {
    if (options_.no_color.has_value()) return *options_.no_color;
    return no_color_enabled();
}

// Python Segment.adjust_line_length: crop over-long lines at cell
// boundaries, or pad short lines with a style-`style` segment.
static std::vector<Segment> adjust_line_length(std::vector<Segment>&& line,
                                               size_t length, const Style* style,
                                               bool pad) {
    size_t line_length = 0;
    for (const auto& s : line) line_length += unicode::string_cell_len(s.text);
    if (line_length < length) {
        if (pad)
            line.push_back({std::string(length - line_length, ' '),
                            style ? *style : detail::kNoneStyle()});
        return std::move(line);
    }
    if (line_length == length) return std::move(line);
    std::vector<Segment> out;
    size_t cur = 0;
    for (auto& s : line) {
        size_t sl = unicode::string_cell_len(s.text);
        if (cur + sl < length) {
            out.push_back(std::move(s));
            cur += sl;
        } else {
            out.push_back({crop_cells(s.text, length - cur), s.style});
            break;
        }
    }
    return out;
}

std::vector<std::vector<Segment>> Console::render_lines(
    const std::vector<AnyRenderable>& renderables, const Options& opt,
    const Style* style, bool pad) const {
    std::vector<Segment> segs;
    for (const auto& r : renderables) {
        auto s = r.render(*this, opt);
        segs.insert(segs.end(), std::make_move_iterator(s.begin()),
                    std::make_move_iterator(s.end()));
    }
    if (style && style->truthy())
        for (auto& s : segs) s.style = *style + s.style;

    std::vector<std::vector<Segment>> lines;
    std::vector<Segment> line;
    for (auto& s : segs) {
        if (s.text.find('\n') == std::string::npos) {
            line.push_back(std::move(s));
            continue;
        }
        std::string_view sv(s.text);
        size_t start = 0;
        for (;;) {
            size_t nl = sv.find('\n', start);
            if (nl == std::string::npos) {
                if (start < sv.size()) line.push_back({std::string(sv.substr(start)), s.style});
                break;
            }
            if (nl > start) line.push_back({std::string(sv.substr(start, nl - start)), s.style});
            lines.push_back(adjust_line_length(std::move(line), opt.width, style, pad));
            line.clear();
            start = nl + 1;
        }
    }
    if (!line.empty())
        lines.push_back(adjust_line_length(std::move(line), opt.width, style, pad));
    // Python render_lines: when options.height is set (C++: > 0), crop lines
    // to the height, then pad with full-width blank segments in `style`.
    if (opt.height > 0) {
        if (lines.size() > opt.height) lines.resize(opt.height);
        while (lines.size() < opt.height)
            lines.push_back({Segment{std::string(opt.width, ' '),
                                     style ? *style : detail::kNoneStyle()}});
    }
    return lines;
}

std::string Console::export_text() const {
    return record_buffer_;
}

std::string Console::export_html(bool inline_styles,
                                 const terminal_theme::TerminalTheme* theme,
                                 bool clear, const std::string& code_format) {
    // Python requires record=True; when not recording the buffer is empty
    // and we render an (empty) document rather than crash.
    std::string out =
        html::render_html(record_segments_, inline_styles, theme, code_format);
    if (clear) {
        record_buffer_.clear();
        record_segments_.clear();
    }
    return out;
}

// Python style=None sentinel: color fields unset (Type::None) with ansi=200
// as an out-of-band marker. Rendered identically to a default style; only
// Segment-repr hashing (export_svg unique_id) observes the difference.
const Style& detail::kNoneStyle() {
    static const Style st = Style{.bold = false, .dim = false, .italic = false,
                                  .underline = false, .reverse = false,
                                  .color = Color{.type = Color::Type::None, .ansi = 200},
                                  .bg_color = Color{}};
    return st;
}

std::string Console::export_svg(const std::string& title,
                                const std::string& unique_id_in,
                                const terminal_theme::TerminalTheme* theme,
                                bool clear, double font_aspect_ratio,
                                const std::string& code_format) {
    using namespace svg;
    const terminal_theme::TerminalTheme* th = theme != nullptr
                                                  ? theme
                                                  : &terminal_theme::kSvgExportTheme();
    const double char_height = 20;
    const double char_width = char_height * font_aspect_ratio;
    const double line_height = char_height * 1.22;         // 24.4

    const int margin_top = 1, margin_right = 1, margin_bottom = 1, margin_left = 1;
    const int padding_top = 40, padding_right = 8, padding_bottom = 8, padding_left = 8;
    const int padding_width = padding_left + padding_right;
    const int padding_height = padding_top + padding_bottom;
    const int margin_width = margin_left + margin_right;
    const int margin_height = margin_top + margin_bottom;

    // Python: snapshot the segments, clear the record buffer (clear=True),
    // then derive the unique_id from the SNAPSHOT.
    const std::vector<Segment> segments = record_segments_;
    if (clear) {
        record_buffer_.clear();
        record_segments_.clear();
    }

    // Deterministic unique_id: adler32 over Python-parity segment reprs + title.
    std::string unique_id = unique_id_in;
    if (unique_id.empty()) {
        std::string repr_data;
        for (const auto& s : segments) repr_data += py_repr_segment(s);
        repr_data += title;
        unique_id = "terminal-" + std::to_string(adler32(repr_data));
    }

    const size_t width = (options_.width > 0) ? options_.width : 80;
    auto lines = svg::split_lines(segments, width);

    std::vector<std::string> text_backgrounds, text_group;
    std::vector<std::pair<std::string, int>> classes; // (css, no)
    auto class_no = [&](const std::string& rules) -> int {
        for (const auto& [css, no] : classes)
            if (css == rules) return no;
        int no = static_cast<int>(classes.size()) + 1;
        classes.emplace_back(rules, no);
        return no;
    };

    for (size_t y = 0; y < lines.size(); ++y) {
        double x = 0;
        for (const auto& seg : lines[y]) {
            const Style& st = seg.style;
            const bool none_style = svg::is_none_style(st);
            Triplet color = (none_style || st.color.type == Color::Type::None) ? theme_foreground(th) : truecolor(st.color, true, th);
            Triplet bgcolor = (none_style || st.bg_color.type == Color::Type::None) ? theme_background(th) : truecolor(st.bg_color, false, th);
            if (st.reverse) std::swap(color, bgcolor);
            if (st.dim) color = blend(color, bgcolor, 0.4);

            std::string rules = "fill: " + hex(color);
            if (st.bold) rules += ";font-weight: bold";
            if (st.italic) rules += ";font-style: italic;";
            if (st.underline) rules += ";text-decoration: underline;";
            if (st.strike) rules += ";text-decoration: line-through;";
            int cls = class_no(rules);
            std::string class_name = "r" + std::to_string(cls);

            bool has_background = false;
            std::string background;
            if (st.reverse) {
                has_background = true;
                background = hex((none_style || st.color.type == Color::Type::None) ? theme_foreground(th) : truecolor(st.color, true, th));
            } else {
                has_background = !none_style && st.bg_color.type != Color::Type::None;
                background = hex(bgcolor);
            }

            size_t text_cells = cell_len(seg.text);
            if (has_background) {
                text_backgrounds.push_back(
                    "<rect fill=\"" + background + "\" x=\"" + fmt_g(x * char_width) +
                    "\" y=\"" + fmt_g(y * line_height + 1.5) +
                    "\" width=\"" + fmt_g(char_width * text_cells) +
                    "\" height=\"" + fmt_g(line_height + 0.25) +
                    "\" shape-rendering=\"crispEdges\"/>");
            }

            // Skip all-space runs (Python parity).
            bool all_spaces = true;
            for (char ch : seg.text)
                if (ch != ' ') { all_spaces = false; break; }
            if (!all_spaces && !seg.text.empty()) {
                text_group.push_back(
                    "<text class=\"" + unique_id + "-" + class_name +
                    "\" x=\"" + fmt_g(x * char_width) +
                    "\" y=\"" + fmt_g(y * line_height + char_height) +
                    "\" textLength=\"" + fmt_g(char_width * py_len(seg.text)) +
                    "\" clip-path=\"url(#" + unique_id + "-line-" + std::to_string(y) +
                    ")\">" + escape_svg_text(seg.text) + "</text>");
            }
            x += text_cells;
        }
    }

    // Per-line clipPaths — Python parity: range(y) excludes the last line.
    // Python initializes y=0 before the line loop, so an empty record still
    // renders one terminal row: terminal_height = (y+1)*line_height - 1.
    const size_t line_count = std::max<size_t>(1, lines.size());
    std::string lines_svg;
    for (size_t line_no = 0; line_no + 1 < lines.size(); ++line_no) {
        double offset = line_no * line_height + 1.5;
        lines_svg += "<clipPath id=\"" + unique_id + "-line-" + std::to_string(line_no) + "\">\n";
        lines_svg += "    <rect x=\"0\" y=\"" + fmt_g(offset) + "\" width=\"" + fmt_g(char_width * width) +
                     "\" height=\"" + fmt_g(line_height + 0.25) + "\"/>\n";
        lines_svg += "            </clipPath>";
        if (line_no + 2 < lines.size()) lines_svg += "\n";
    }

    std::string styles;
    for (size_t i = 0; i < classes.size(); ++i) {
        styles += "." + unique_id + "-r" + std::to_string(classes[i].second) + " { " + classes[i].first + " }";
        if (i + 1 < classes.size()) styles += "\n";
    }

    double terminal_width_chrome = std::ceil(width * char_width + padding_width);
    double terminal_height_chrome = line_count * line_height + padding_height;
    double terminal_width_clip = char_width * width - 1;
    double terminal_height_clip = line_count * line_height - 1;

    std::string chrome =
        "<rect fill=\"" + hex(theme_background(th)) + "\" stroke=\"rgba(255,255,255,0.35)\" stroke-width=\"1\"" +
        " x=\"" + std::to_string(margin_left) + "\" y=\"" + std::to_string(margin_top) +
        "\" width=\"" + fmt_g(terminal_width_chrome) + "\" height=\"" + fmt_g(terminal_height_chrome) +
        "\" rx=\"8\"/>";
    if (!title.empty()) {
        chrome += "<text class=\"" + unique_id + "-title\" fill=\"" + hex(theme_foreground(th)) +
                  "\" text-anchor=\"middle\" x=\"" + fmt_g(terminal_width_chrome / 2) +
                  "\" y=\"" + std::to_string(margin_top + static_cast<int>(char_height) + 6) + "\">" +
                  escape_svg_text(title) + "</text>";
    }
    chrome += "\n            <g transform=\"translate(26,22)\">\n"
              "            <circle cx=\"0\" cy=\"0\" r=\"7\" fill=\"#ff5f57\"/>\n"
              "            <circle cx=\"22\" cy=\"0\" r=\"7\" fill=\"#febc2e\"/>\n"
              "            <circle cx=\"44\" cy=\"0\" r=\"7\" fill=\"#28c840\"/>\n"
              "            </g>\n        ";

    std::string backgrounds, matrix;
    for (const auto& b : text_backgrounds) backgrounds += b;
    for (const auto& t : text_group) matrix += t;

    // CONSOLE_SVG_FORMAT template (rich/_export_format.py) via str.format.
    const std::string& tpl = code_format.empty() ? svg_code_format_default()
                                                 : code_format;
    return format_code_format(tpl, {
        {"unique_id", unique_id},
        {"char_width", fmt_g(char_width)},
        {"char_height", fmt_g(char_height)},
        {"line_height", fmt_g(line_height)},
        // Python: math.ceil -> int (chrome box), float (clip rect).
        {"terminal_width", py_str_float(terminal_width_clip)},
        {"terminal_height", py_str_float(terminal_height_clip)},
        {"width", fmt_g(terminal_width_chrome + margin_width)},
        {"height", py_str_float(terminal_height_chrome + margin_height)},
        {"terminal_x", std::to_string(margin_left + padding_left)},
        {"terminal_y", std::to_string(margin_top + padding_top)},
        {"styles", styles},
        {"chrome", chrome},
        {"backgrounds", backgrounds},
        {"matrix", matrix},
        {"lines", lines_svg},
    });
}

namespace {
// Python Text.truncate parity on a raw string: cut at max cells (a wide
// character is dropped whole).
inline std::string rule_truncate(std::string s, size_t max_cells) {
    size_t used = 0;
    size_t i = 0;
    std::string_view sv(s);
    while (i < s.size()) {
        size_t j = i;
        char32_t cp = unicode::decode_utf8(sv, j);
        size_t cw = static_cast<size_t>(unicode::get_character_cell_size(cp));
        if (used + cw > max_cells) break;
        used += cw;
        i = j;
    }
    s.resize(i);
    return s;
}
// Python Text.truncate(overflow="ellipsis") parity.
inline std::string rule_truncate_ellipsis(std::string s, size_t max_cells) {
    if (unicode::string_cell_len(s) <= max_cells) return s;
    if (max_cells == 0) return std::string();
    return rule_truncate(std::move(s), max_cells - 1) + std::string("\xe2\x80\xa6");
}
} // namespace

std::vector<Segment> render_item(const Rule& r, const Console& c, const Options& opt) {
    size_t width = (r.width > 0) ? r.width : ((opt.width > 0) ? opt.width : 80);
    std::string chars = r.characters.empty() ? std::string("\xe2\x94\x80") : r.characters;
    size_t chars_len = unicode::string_cell_len(chars);
    if (chars_len == 0) {
        chars = "-";
        chars_len = 1; // Python raises ValueError here; stay robust
    }
    // Python: dash style = console.get_style(self.style); default "rule.line".
    Style dash_style;
    try {
        dash_style = c.get_style(r.style.empty() ? std::string_view("rule.line") : std::string_view(r.style), "");
    } catch (const std::exception&) {
        dash_style = c.get_style("rule.line");
    }

    // No title: characters * (width // chars_len + 1), truncated to width.
    if (r.title.empty()) {
        std::string line = rule_truncate(repeat_utf8_core(chars, (width / chars_len) + 1), width);
        std::vector<Segment> out;
        out.push_back({line + "\n", dash_style});
        return out;
    }

    // Python: title is a markup string rendered with the "rule.text" base
    // style (null by default); newlines → spaces, tabs expanded.
    auto title_segs = parse_markup(r.title);
    for (auto& s : title_segs) {
        std::string t;
        t.reserve(s.text.size());
        for (char ch : s.text) {
            if (ch == '\n') t.push_back(' ');
            else t.push_back(ch);
        }
        s.text = std::move(t);
    }

    size_t title_len = 0;
    for (const auto& s : title_segs) title_len += unicode::string_cell_len(s.text);
    if (title_len == 0) title_segs.clear();

    std::vector<Segment> out;

    if (title_segs.empty()) {
        std::string line = rule_truncate(repeat_utf8_core(chars, (width / chars_len) + 1), width);
        out.push_back({line + "\n", dash_style});
        return out;
    }

    if (r.align == Rule::Align::Center) {
        // Python: truncate(width - 4, ellipsis); side_width = (width - len)//2;
        // left = chars*(side_width//chars_len + 1) truncated to side_width - 1;
        // right_length = width - left - title; right = same repeat truncated.
        // The composed line is then set_cell_size(width) (truncates the
        // right end by one dash — the math below yields the same result
        // directly).
        size_t truncate_width = (width >= 4) ? (width - 4) : 0;
        if (truncate_width == 0) {
            std::string line = rule_truncate(repeat_utf8_core(chars, (width / chars_len) + 1), width);
            out.push_back({line + "\n", dash_style});
            return out;
        }
        auto title_trunc = title_segs;
        size_t tl = title_len;
        if (tl > truncate_width) {
            // Cell-based ellipsis truncation across the run.
            std::string flat;
            for (const auto& s : title_trunc) flat += s.text;
            std::string cut = rule_truncate_ellipsis(std::move(flat), truncate_width);
            title_trunc = {{cut, title_trunc.front().style}};
            tl = unicode::string_cell_len(cut);
        }
        size_t side_width = (width - tl) / 2;
        size_t left_len = (side_width >= 1) ? (side_width - 1) : 0;
        std::string left = rule_truncate(repeat_utf8_core(chars, (side_width / chars_len) + 1), left_len);
        // Python: right = repeat truncated to (width - left - title), then
        // set_cell_size(width) trims two dashes from the right end
        // (the composed line is width + 2 cells) → right = width - left - title - 2.
        size_t right_len = (width >= unicode::string_cell_len(left) + tl + 2)
                               ? (width - unicode::string_cell_len(left) - tl - 2)
                               : 0;
        std::string right = rule_truncate(repeat_utf8_core(chars, (side_width / chars_len) + 1), right_len);
        out.push_back({left + " ", dash_style});
        for (auto& s : title_trunc) out.push_back({std::move(s.text), s.style});
        out.push_back({" " + right + "\n", dash_style});
    } else if (r.align == Rule::Align::Left) {
        size_t truncate_width = (width >= 2) ? (width - 2) : 0;
        std::string flat;
        for (const auto& s : title_segs) flat += s.text;
        std::string cut = rule_truncate_ellipsis(std::move(flat), truncate_width);
        size_t cut_len = unicode::string_cell_len(cut);
        out.push_back({cut, title_segs.front().style});
        out.push_back({" ", Style{}});
        size_t dashes = (width >= cut_len + 1) ? (width - cut_len - 1) : 0;
        out.push_back({repeat_utf8_core(chars, dashes) + "\n", dash_style});
    } else {
        size_t truncate_width = (width >= 2) ? (width - 2) : 0;
        std::string flat;
        for (const auto& s : title_segs) flat += s.text;
        std::string cut = rule_truncate_ellipsis(std::move(flat), truncate_width);
        size_t cut_len = unicode::string_cell_len(cut);
        size_t dashes = (width >= cut_len + 1) ? (width - cut_len - 1) : 0;
        out.push_back({repeat_utf8_core(chars, dashes), dash_style});
        out.push_back({" ", Style{}});
        out.push_back({cut + "\n", title_segs.front().style});
    }
    return out;
}

std::pair<size_t, size_t> measure_item(const Rule& r, const Console&, const Options& opt) {
    size_t w = (r.width > 0) ? r.width : opt.width;
    return {w, 1};
}

namespace {
// Python STYLE_ATTRIBUTES: markup words that set a style attribute.
struct AttrWord {
    const char* name;
    uint16_t explicit_bit;
};
constexpr AttrWord kAttrWords[] = {
    {"bold", 0x0001},   {"b", 0x0001},
    {"dim", 0x0002},    {"d", 0x0002},
    {"italic", 0x0004}, {"i", 0x0004},
    {"underline", 0x0008}, {"u", 0x0008},
    {"underline2", 0x0200}, {"uu", 0x0200},
    {"blink", 0x0040},
    {"blink2", 0x0080},
    {"reverse", 0x0010}, {"r", 0x0010},
    {"conceal", 0x0100}, {"c", 0x0100},
    {"strike", 0x0020},  {"s", 0x0020},
    {"frame", 0x0400},
    {"encircle", 0x0800},
    {"overline", 0x1000}, {"o", 0x1000},
};

// Python Color.parse: "default", ANSI_COLOR_NAMES (256 words), and the
// RE_COLOR forms  #rrggbb / color(N) / rgb(r,g,b) (ints, spaces allowed).
// "color(N)" with N<16 is a STANDARD color in Python (SGR 30-37/90-97),
// N>=16 is EIGHT_BIT (SGR 38;5;N).
bool parse_color_word(std::string_view w, Color& out) {
    auto lower_copy = [w]() {
        std::string s(w);
        for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    std::string lw = lower_copy();
    static const struct { const char* name; int ansi; } kNamed[] = {
        {"black", 30},    {"red", 31},     {"green", 32},    {"yellow", 33},
        {"blue", 34},     {"magenta", 35}, {"cyan", 36},     {"white", 37},
        {"bright_black", 90}, {"bright_red", 91}, {"bright_green", 92},
        {"bright_yellow", 93}, {"bright_blue", 94}, {"bright_magenta", 95},
        {"bright_cyan", 96}, {"bright_white", 97},
    };
    for (const auto& n : kNamed)
        if (lw == n.name) { out = Color::from_ansi(static_cast<uint8_t>(n.ansi)); return true; }
    if (lw == "default") { out = Color::dflt(); return true; }
    // Python rich.color.ANSI_COLOR_NAMES entries with 8-bit indices (235 total;
    // 16 standard handled above). E.g. "grey23" -> 237.
    static const struct { const char* name; int ansi; } kAnsiColorNames[] = {
        {"grey0", 16}, {"gray0", 16}, {"navy_blue", 17},
        {"dark_blue", 18}, {"blue3", 20}, {"blue1", 21},
        {"dark_green", 22}, {"deep_sky_blue4", 25}, {"dodger_blue3", 26},
        {"dodger_blue2", 27}, {"green4", 28}, {"spring_green4", 29},
        {"turquoise4", 30}, {"deep_sky_blue3", 32}, {"dodger_blue1", 33},
        {"green3", 40}, {"spring_green3", 41}, {"dark_cyan", 36},
        {"light_sea_green", 37}, {"deep_sky_blue2", 38}, {"deep_sky_blue1", 39},
        {"spring_green2", 47}, {"cyan3", 43}, {"dark_turquoise", 44},
        {"turquoise2", 45}, {"green1", 46}, {"spring_green1", 48},
        {"medium_spring_green", 49}, {"cyan2", 50}, {"cyan1", 51},
        {"dark_red", 88}, {"deep_pink4", 125}, {"purple4", 55},
        {"purple3", 56}, {"blue_violet", 57}, {"orange4", 94},
        {"grey37", 59}, {"gray37", 59}, {"medium_purple4", 60},
        {"slate_blue3", 62}, {"royal_blue1", 63}, {"chartreuse4", 64},
        {"dark_sea_green4", 71}, {"pale_turquoise4", 66}, {"steel_blue", 67},
        {"steel_blue3", 68}, {"cornflower_blue", 69}, {"chartreuse3", 76},
        {"cadet_blue", 73}, {"sky_blue3", 74}, {"steel_blue1", 81},
        {"pale_green3", 114}, {"sea_green3", 78}, {"aquamarine3", 79},
        {"medium_turquoise", 80}, {"chartreuse2", 112}, {"sea_green2", 83},
        {"sea_green1", 85}, {"aquamarine1", 122}, {"dark_slate_gray2", 87},
        {"dark_magenta", 91}, {"dark_violet", 128}, {"purple", 129},
        {"light_pink4", 95}, {"plum4", 96}, {"medium_purple3", 98},
        {"slate_blue1", 99}, {"yellow4", 106}, {"wheat4", 101},
        {"grey53", 102}, {"gray53", 102}, {"light_slate_grey", 103},
        {"light_slate_gray", 103}, {"medium_purple", 104}, {"light_slate_blue", 105},
        {"dark_olive_green3", 149}, {"dark_sea_green", 108}, {"light_sky_blue3", 110},
        {"sky_blue2", 111}, {"dark_sea_green3", 150}, {"dark_slate_gray3", 116},
        {"sky_blue1", 117}, {"chartreuse1", 118}, {"light_green", 120},
        {"pale_green1", 156}, {"dark_slate_gray1", 123}, {"red3", 160},
        {"medium_violet_red", 126}, {"magenta3", 164}, {"dark_orange3", 166},
        {"indian_red", 167}, {"hot_pink3", 168}, {"medium_orchid3", 133},
        {"medium_orchid", 134}, {"medium_purple2", 140}, {"dark_goldenrod", 136},
        {"light_salmon3", 173}, {"rosy_brown", 138}, {"grey63", 139},
        {"gray63", 139}, {"medium_purple1", 141}, {"gold3", 178},
        {"dark_khaki", 143}, {"navajo_white3", 144}, {"grey69", 145},
        {"gray69", 145}, {"light_steel_blue3", 146}, {"light_steel_blue", 147},
        {"yellow3", 184}, {"dark_sea_green2", 157}, {"light_cyan3", 152},
        {"light_sky_blue1", 153}, {"green_yellow", 154}, {"dark_olive_green2", 155},
        {"dark_sea_green1", 193}, {"pale_turquoise1", 159}, {"deep_pink3", 162},
        {"magenta2", 200}, {"hot_pink2", 169}, {"orchid", 170},
        {"medium_orchid1", 207}, {"orange3", 172}, {"light_pink3", 174},
        {"pink3", 175}, {"plum3", 176}, {"violet", 177},
        {"light_goldenrod3", 179}, {"tan", 180}, {"misty_rose3", 181},
        {"thistle3", 182}, {"plum2", 183}, {"khaki3", 185},
        {"light_goldenrod2", 222}, {"light_yellow3", 187}, {"grey84", 188},
        {"gray84", 188}, {"light_steel_blue1", 189}, {"yellow2", 190},
        {"dark_olive_green1", 192}, {"honeydew2", 194}, {"light_cyan1", 195},
        {"red1", 196}, {"deep_pink2", 197}, {"deep_pink1", 199},
        {"magenta1", 201}, {"orange_red1", 202}, {"indian_red1", 204},
        {"hot_pink", 206}, {"dark_orange", 208}, {"salmon1", 209},
        {"light_coral", 210}, {"pale_violet_red1", 211}, {"orchid2", 212},
        {"orchid1", 213}, {"orange1", 214}, {"sandy_brown", 215},
        {"light_salmon1", 216}, {"light_pink1", 217}, {"pink1", 218},
        {"plum1", 219}, {"gold1", 220}, {"navajo_white1", 223},
        {"misty_rose1", 224}, {"thistle1", 225}, {"yellow1", 226},
        {"light_goldenrod1", 227}, {"khaki1", 228}, {"wheat1", 229},
        {"cornsilk1", 230}, {"grey100", 231}, {"gray100", 231},
        {"grey3", 232}, {"gray3", 232}, {"grey7", 233},
        {"gray7", 233}, {"grey11", 234}, {"gray11", 234},
        {"grey15", 235}, {"gray15", 235}, {"grey19", 236},
        {"gray19", 236}, {"grey23", 237}, {"gray23", 237},
        {"grey27", 238}, {"gray27", 238}, {"grey30", 239},
        {"gray30", 239}, {"grey35", 240}, {"gray35", 240},
        {"grey39", 241}, {"gray39", 241}, {"grey42", 242},
        {"gray42", 242}, {"grey46", 243}, {"gray46", 243},
        {"grey50", 244}, {"gray50", 244}, {"grey54", 245},
        {"gray54", 245}, {"grey58", 246}, {"gray58", 246},
        {"grey62", 247}, {"gray62", 247}, {"grey66", 248},
        {"gray66", 248}, {"grey70", 249}, {"gray70", 249},
        {"grey74", 250}, {"gray74", 250}, {"grey78", 251},
        {"gray78", 251}, {"grey82", 252}, {"gray82", 252},
        {"grey85", 253}, {"gray85", 253}, {"grey89", 254},
        {"gray89", 254}, {"grey93", 255}, {"gray93", 255},
    };
    for (const auto& n : kAnsiColorNames)
        if (lw == n.name) { out = Color::charcoal(static_cast<uint8_t>(n.ansi)); return true; }
    if (lw.size() > 7 && lw.compare(0, 6, "color(") == 0 && lw.back() == ')') {
        const std::string_view num = lw.substr(6, lw.size() - 7);
        int n = 0;
        for (char c : num) {
            if (c < '0' || c > '9') return false;
            n = n * 10 + (c - '0');
        }
        if (n > 255) return false;
        if (n < 16) {
            out = Color::from_ansi(static_cast<uint8_t>(n < 8 ? 30 + n : 90 + n - 8));
            return true;
        }
        out = Color::charcoal(static_cast<uint8_t>(n));
        return true;
    }
    if (w.size() == 7 && w[0] == '#') {
        auto hex = [](std::string_view s, int& v) {
            v = 0;
            for (char c : s) {
                int d;
                if (c >= '0' && c <= '9') d = c - '0';
                else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
                else return false;
                v = v * 16 + d;
            }
            return true;
        };
        int r, g, b;
        if (!hex(w.substr(1, 2), r) || !hex(w.substr(3, 2), g) || !hex(w.substr(5, 2), b))
            return false;
        out = Color::rgb(static_cast<uint8_t>(r), static_cast<uint8_t>(g),
                         static_cast<uint8_t>(b));
        return true;
    }
    if (w.size() > 5 && w.compare(0, 4, "rgb(") == 0 && w.back() == ')') {
        // Python: components = color_rgb.split(","); int() each (surrounding
        // whitespace allowed, empty rejected).
        std::string inner(w.substr(4, w.size() - 5));
        std::vector<std::string> parts;
        std::string cur;
        for (char c : inner) {
            if (c == ',') {
                parts.push_back(cur);
                cur.clear();
            } else
                cur.push_back(c);
        }
        parts.push_back(cur);
        if (parts.size() != 3) return false;
        int vals[3];
        for (int p = 0; p < 3; ++p) {
            size_t b = parts[p].find_first_not_of(" \t");
            size_t e = parts[p].find_last_not_of(" \t");
            if (b == std::string::npos) return false;
            int n = 0;
            for (size_t q = b; q <= e; ++q) {
                char c = parts[p][q];
                if (c < '0' || c > '9') return false;
                n = n * 10 + (c - '0');
            }
            vals[p] = n;
        }
        if (vals[0] > 255 || vals[1] > 255 || vals[2] > 255) return false;
        out = Color::rgb(static_cast<uint8_t>(vals[0]), static_cast<uint8_t>(vals[1]),
                         static_cast<uint8_t>(vals[2]));
        return true;
    }
    return false;
}

namespace {
// Python Color.parse ColorParseError text for a word that fails
// parse_color_word (embedded into StyleSyntaxError by Style.parse).
// *value_error: Python raises a raw ValueError for int() of an empty field
// (not wrapped in StyleSyntaxError) — callers throw std::invalid_argument
// with that text instead.
std::string color_error_text(std::string_view w, bool& value_error) {
    value_error = false;
    std::string s(w);
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // RE_COLOR: color\(([0-9]{1,3})\)$ matched, number > 255.
    if (s.size() >= 8 && s.compare(0, 6, "color(") == 0 && s.back() == ')') {
        std::string_view num = s.substr(6, s.size() - 7);
        bool digits = !num.empty();
        long long n = 0;
        for (char c : num) {
            if (c < '0' || c > '9') { digits = false; break; }
            n = n * 10 + (c - '0');
        }
        if (digits && num.size() <= 3 && n > 255)
            return "color number must be <= 255 in '" + std::string(w) + "'";
    }
    // RE_COLOR: rgb\(([\d\s,]+)\)$ — digits/spaces/commas only.
    if (s.size() > 5 && s.compare(0, 4, "rgb(") == 0 && s.back() == ')') {
        std::string_view inner = s.substr(4, s.size() - 5);
        bool ok_chars = !inner.empty();
        for (char c : inner)
            if (!(c >= '0' && c <= '9') && c != ' ' && c != ',') { ok_chars = false; break; }
        if (ok_chars) {
            int comps = 1;
            for (char c : inner)
                if (c == ',') ++comps;
            if (comps != 3)
                return "expected three components in '" + std::string(w) + "'";
            size_t start = 0;
            for (int f = 0; f < 3; ++f) {
                const size_t e = inner.find(',', start);
                const std::string_view part = (e == std::string_view::npos)
                                                   ? inner.substr(start)
                                                   : inner.substr(start, e - start);
                const size_t b2 = part.find_first_not_of(" \t");
                if (b2 == std::string_view::npos) {
                    value_error = true;
                    return std::string("invalid literal for int() with base 10: '") +
                           std::string(part) + "'";
                }
                long long v = 0;
                for (size_t q = b2; q < part.size(); ++q) v = v * 10 + (part[q] - '0');
                if (v > 255)
                    return "color components must be <= 255 in '" + std::string(w) + "'";
                start = (e == std::string_view::npos) ? part.size() : e + 1;
            }
        }
    }
    return "'" + std::string(w) + "' is not a valid color";
}
} // namespace

// Python Style.parse attribute handling (both the plain word and the
// "not <word>" negation): set the attribute + its explicit bit.
void apply_attr(const AttrWord& a, Style& st, bool value) {
    st.explicit_bits = static_cast<uint16_t>(st.explicit_bits | a.explicit_bit);
    switch (a.explicit_bit) {
    case 0x0001: st.bold = value; break;
    case 0x0002: st.dim = value; break;
    case 0x0004: st.italic = value; break;
    case 0x0008: st.underline = value; break;
    case 0x0200: st.underline2 = value; break;
    case 0x0040: st.blink = value; break;
    case 0x0080: st.blink2 = value; break;
    case 0x0010: st.reverse = value; break;
    case 0x0100: st.conceal = value; break;
    case 0x0020: st.strike = value; break;
    case 0x0400: st.frame = value; break;
    case 0x0800: st.encircle = value; break;
    case 0x1000: st.overline = value; break;
    }
}

// Applies one style word to `st` (Python: StyleStack.push(Style.parse(word))
// semantics — the word is a full style definition; only the single-word
// forms occur in practice via next_tag_word's "on X" merge).
bool apply_tag(std::string_view tag, Style& st) {
    for (const auto& a : kAttrWords) {
        if (tag == a.name) {
            apply_attr(a, st, true);
            return true;
        }
    }
    if (tag.rfind("on ", 0) == 0) {
        Color bg;
        return parse_color_word(tag.substr(3), bg) && (st.bg_color = bg, true);
    }
    Color fg;
    return parse_color_word(tag, fg) && (st.color = fg, true);
}

// Next tag word; merges the two-word "on <color>" form into one token
// (Python StyleSyntax treats "on blue" as a single background spec).
// tstart is clamped to tag.size() (calling it past the end yields "").
std::string_view next_tag_word(std::string_view tag, size_t& tstart) {
    if (tstart >= tag.size()) {
        tstart = tag.size();
        return {};
    }
    size_t tend = tag.find(' ', tstart);
    if (tend == std::string_view::npos) tend = tag.size();
    std::string_view word = tag.substr(tstart, tend - tstart);
    if (word == "on" && tend < tag.size()) {
        size_t w2end = tag.find(' ', tend + 1);
        if (w2end == std::string_view::npos) w2end = tag.size();
        word = tag.substr(tstart, w2end - tstart);
        tstart = (w2end < tag.size()) ? w2end + 1 : tag.size();
    } else {
        tstart = (tend < tag.size()) ? tend + 1 : tag.size();
    }
    return word;
}
} // namespace

// =====================================================================
// Theme system (rich.theme + rich.default_styles)
// =====================================================================

// Python Style.parse on a full definition: whitespace-separated words, each
// applied in order; "on <color>" counts as one spec (background). A whole
// definition of "none" is the null style; "link <url>" sets the hyperlink.
Style parse_style_def(std::string_view definition) {
    Style out;
    size_t pos = 0;
    auto next_word = [&definition, &pos](std::string_view& word) {
        while (pos < definition.size() && (definition[pos] == ' ' || definition[pos] == '\t'))
            pos++;
        if (pos >= definition.size()) { word = std::string_view(); return; }
        size_t end = pos;
        while (end < definition.size() && definition[end] != ' ' && definition[end] != '\t')
            end++;
        word = definition.substr(pos, end - pos);
        pos = end;
    };
    {
        // Python: if style_definition.strip() == "none" -> Style.null().
        size_t a = 0, b = definition.size();
        while (a < b && (definition[a] == ' ' || definition[a] == '\t')) ++a;
        while (b > a && (definition[b - 1] == ' ' || definition[b - 1] == '\t')) --b;
        if (definition.compare(a, b - a, "none") == 0) return out;
    }
    std::string_view word;
    while (next_word(word), !word.empty()) {
        if (word == "link") {
            // Python: link = next(words, ""); empty -> URL expected error.
            std::string_view url;
            next_word(url);
            if (url.empty())
                throw StyleSyntaxError("URL expected after 'link'");
            out.link = std::string(url);
            continue;
        }
        if (word == "on") {
            std::string_view color;
            next_word(color);
            if (color.empty())
                throw StyleSyntaxError("color expected after 'on'");
            if (!apply_tag("on " + std::string(color), out)) {
                bool ve = false;
                const std::string err = color_error_text(color, ve);
                if (ve) throw std::invalid_argument(err);
                throw StyleSyntaxError(std::string("unable to parse '") +
                                       std::string(color) +
                                       "' as background color; " + err);
            }
            continue;
        }
        if (word == "not") {
            // Python: word = next(words, ""); STYLE_ATTRIBUTES.get(word)
            // must be an attribute name (a color here is a syntax error).
            std::string_view attr;
            next_word(attr);
            bool found = false;
            for (const auto& a : kAttrWords) {
                if (attr == a.name) {
                    apply_attr(a, out, false);
                    found = true;
                    break;
                }
            }
            if (!found)
                throw StyleSyntaxError(std::string("expected style attribute after 'not', found '") +
                                       std::string(attr) + "'");
            continue;
        }
        if (!apply_tag(word, out))
            // Python Style.parse: an unrecognized word is tried as a color;
            // failing that raises StyleSyntaxError with the ColorParseError
            // text embedded (or a raw ValueError for int() of an empty rgb
            // field, mirrored as std::invalid_argument).
            {
                bool ve = false;
                const std::string err = color_error_text(word, ve);
                if (ve) throw std::invalid_argument(err);
                throw StyleSyntaxError(std::string("unable to parse '") +
                                       std::string(word) + "' as color; " + err);
            }
    }
    return out;
}

const std::map<std::string, Style>& default_styles() {
    // Entry builder: `on_bits` = attribute bits set to True, `off_bits` =
    // additional bits explicitly set (to False) in Python's constructor —
    // tracked via Style.explicit_bits, invisible to SGR emission.
    auto mk = [](uint16_t on_bits, uint16_t off_bits = 0,
                 Color fg = Color{}, Color bg = Color{}) {
        Style s;
        s.explicit_bits = static_cast<uint16_t>(on_bits | off_bits);
        s.bold = (on_bits & 0x0001) != 0;
        s.dim = (on_bits & 0x0002) != 0;
        s.italic = (on_bits & 0x0004) != 0;
        s.underline = (on_bits & 0x0008) != 0;
        s.reverse = (on_bits & 0x0010) != 0;
        s.strike = (on_bits & 0x0020) != 0;
        s.blink = (on_bits & 0x0040) != 0;
        s.blink2 = (on_bits & 0x0080) != 0;
        s.conceal = (on_bits & 0x0100) != 0;
        s.underline2 = (on_bits & 0x0200) != 0;
        s.frame = (on_bits & 0x0400) != 0;
        s.encircle = (on_bits & 0x0800) != 0;
        s.overline = (on_bits & 0x1000) != 0;
        s.color = fg;
        s.bg_color = bg;
        return s;
    };
    const Color black = Color::from_ansi(30), red = Color::from_ansi(31);
    const Color green = Color::from_ansi(32), yellow = Color::from_ansi(33);
    const Color blue = Color::from_ansi(34), magenta = Color::from_ansi(35);
    const Color cyan = Color::from_ansi(36), white = Color::from_ansi(37);
    const Color bred = Color::from_ansi(91), bgreen = Color::from_ansi(92);
    const Color byellow = Color::from_ansi(93), bblue = Color::from_ansi(94);
    const Color bmagenta = Color::from_ansi(95), bcyan = Color::from_ansi(96);
    static const std::map<std::string, Style> styles = {
        {"none", mk(0)},
        {"reset", mk(0, 0x01FF, Color::dflt(), Color::dflt())},
        {"dim", mk(0x0002)},
        {"bright", mk(0, 0x0002)},  // Style(dim=False)
        {"bold", mk(0x0001)},
        {"strong", mk(0x0001)},
        {"code", mk(0x0011)},
        {"italic", mk(0x0004)},
        {"emphasize", mk(0x0004)},
        {"underline", mk(0x0008)},
        {"blink", mk(0x0040)},
        {"blink2", mk(0x0080)},
        {"reverse", mk(0x0010)},
        {"strike", mk(0x0020)},
        {"black", mk(0, 0, black)},
        {"red", mk(0, 0, red)},
        {"green", mk(0, 0, green)},
        {"yellow", mk(0, 0, yellow)},
        {"magenta", mk(0, 0, magenta)},
        {"cyan", mk(0, 0, cyan)},
        {"white", mk(0, 0, white)},
        {"inspect.attr", mk(0x0004, 0, yellow)},
        {"inspect.attr.dunder", mk(0x0004, 0x0002, yellow)},
        {"inspect.callable", mk(0x0001, 0, red)},
        {"inspect.async_def", mk(0x0004, 0, bcyan)},
        {"inspect.def", mk(0x0004, 0, bcyan)},
        {"inspect.class", mk(0x0004, 0, bcyan)},
        {"inspect.error", mk(0x0001, 0, red)},
        {"inspect.equals", mk(0)},
        {"inspect.help", mk(0, 0, cyan)},
        {"inspect.doc", mk(0x0002)},
        {"inspect.value.border", mk(0, 0, green)},
        {"live.ellipsis", mk(0x0001, 0, red)},
        {"layout.tree.row", mk(0, 0x0002, red)},
        {"layout.tree.column", mk(0, 0x0002, blue)},
        {"logging.keyword", mk(0x0001, 0, yellow)},
        {"logging.level.notset", mk(0x0002)},
        {"logging.level.debug", mk(0, 0, green)},
        {"logging.level.info", mk(0, 0, blue)},
        {"logging.level.warning", mk(0, 0, yellow)},
        {"logging.level.error", mk(0x0001, 0, red)},
        {"logging.level.critical", mk(0x0011, 0, red)},
        {"log.level", mk(0)},
        {"log.time", mk(0x0002, 0, cyan)},
        {"log.message", mk(0)},
        {"log.path", mk(0x0002)},
        {"repr.ellipsis", mk(0, 0, yellow)},
        {"repr.indent", mk(0x0002, 0, green)},
        {"repr.error", mk(0x0001, 0, red)},
        {"repr.str", mk(0, 0x0006, green)},
        {"repr.brace", mk(0x0001)},
        {"repr.comma", mk(0x0001)},
        {"repr.ipv4", mk(0x0001, 0, bgreen)},
        {"repr.ipv6", mk(0x0001, 0, bgreen)},
        {"repr.eui48", mk(0x0001, 0, bgreen)},
        {"repr.eui64", mk(0x0001, 0, bgreen)},
        {"repr.tag_start", mk(0x0001)},
        {"repr.tag_name", mk(0x0001, 0, bmagenta)},
        {"repr.tag_contents", mk(0, 0, Color::dflt())},
        {"repr.tag_end", mk(0x0001)},
        {"repr.attrib_name", mk(0, 0x0004, yellow)},
        {"repr.attrib_equal", mk(0x0001)},
        {"repr.attrib_value", mk(0, 0x0004, magenta)},
        {"repr.number", mk(0x0001, 0x0004, cyan)},
        {"repr.number_complex", mk(0x0001, 0x0004, cyan)},
        {"repr.bool_true", mk(0x0004, 0, bgreen)},
        {"repr.bool_false", mk(0x0004, 0, bred)},
        {"repr.none", mk(0x0004, 0, magenta)},
        {"repr.url", mk(0x0008, 0x0005, bblue)},
        {"repr.uuid", mk(0, 0x0001, byellow)},
        {"repr.call", mk(0x0001, 0, magenta)},
        {"repr.path", mk(0, 0, magenta)},
        {"repr.filename", mk(0, 0, bmagenta)},
        {"rule.line", mk(0, 0, bgreen)},
        {"rule.text", mk(0)},
        {"json.brace", mk(0x0001)},
        {"json.bool_true", mk(0x0004, 0, bgreen)},
        {"json.bool_false", mk(0x0004, 0, bred)},
        {"json.null", mk(0x0004, 0, magenta)},
        {"json.number", mk(0x0001, 0x0004, cyan)},
        {"json.str", mk(0, 0x0006, green)},
        {"json.key", mk(0x0001, 0, blue)},
        {"prompt", mk(0)},
        {"prompt.choices", mk(0x0001, 0, magenta)},
        {"prompt.default", mk(0x0001, 0, cyan)},
        {"prompt.invalid", mk(0, 0, red)},
        {"prompt.invalid.choice", mk(0, 0, red)},
        {"pretty", mk(0)},
        {"scope.border", mk(0, 0, blue)},
        {"scope.key", mk(0x0004, 0, yellow)},
        {"scope.key.special", mk(0x0004, 0x0002, yellow)},
        {"scope.equals", mk(0, 0, red)},
        {"table.header", mk(0x0001)},
        {"table.footer", mk(0x0001)},
        {"table.cell", mk(0)},
        {"table.title", mk(0x0004)},
        {"table.caption", mk(0x0004, 0x0002)},
        {"traceback.error", mk(0x0004, 0, red)},
        {"traceback.border.syntax_error", mk(0, 0, bred)},
        {"traceback.border", mk(0, 0, red)},
        {"traceback.text", mk(0)},
        {"traceback.title", mk(0x0001, 0, red)},
        {"traceback.exc_type", mk(0x0001, 0, bred)},
        {"traceback.exc_value", mk(0)},
        {"traceback.offset", mk(0x0001, 0, bred)},
        {"traceback.error_range", mk(0x0009)},
        {"traceback.note", mk(0x0001, 0, green)},
        {"traceback.group.border", mk(0, 0, magenta)},
        // Python Color.parse("grey23") = 8-bit gray ramp index 237.
        {"bar.back", mk(0, 0, Color::charcoal(237))},
        {"bar.complete", mk(0, 0, Color::rgb(249, 38, 114))},
        {"bar.finished", mk(0, 0, Color::rgb(114, 156, 31))},
        {"bar.pulse", mk(0, 0, Color::rgb(249, 38, 114))},
        {"progress.description", mk(0)},
        {"progress.filesize", mk(0, 0, green)},
        {"progress.filesize.total", mk(0, 0, green)},
        {"progress.download", mk(0, 0, green)},
        {"progress.elapsed", mk(0, 0, yellow)},
        {"progress.percentage", mk(0, 0, magenta)},
        {"progress.remaining", mk(0, 0, cyan)},
        {"progress.data.speed", mk(0, 0, red)},
        {"progress.spinner", mk(0, 0, green)},
        {"status.spinner", mk(0, 0, green)},
        {"tree", mk(0)},
        {"tree.line", mk(0)},
        {"markdown.paragraph", mk(0)},
        {"markdown.text", mk(0)},
        {"markdown.em", mk(0x0004)},
        {"markdown.emph", mk(0x0004)},
        {"markdown.strong", mk(0x0001)},
        {"markdown.code", mk(0x0001, 0, cyan, black)},
        {"markdown.code_block", mk(0, 0, cyan, black)},
        {"markdown.block_quote", mk(0, 0, magenta)},
        {"markdown.list", mk(0, 0, cyan)},
        {"markdown.item", mk(0)},
        {"markdown.item.bullet", mk(0x0001)},
        {"markdown.item.number", mk(0, 0, cyan)},
        {"markdown.hr", mk(0x0002)},
        {"markdown.h1.border", mk(0)},
        {"markdown.h1", mk(0x0009)},
        {"markdown.h2", mk(0x0008, 0, magenta)},
        {"markdown.h3", mk(0x0001, 0, magenta)},
        {"markdown.h4", mk(0x0004, 0, magenta)},
        {"markdown.h5", mk(0x0004)},
        {"markdown.h6", mk(0x0002)},
        {"markdown.h7", mk(0x0006)},
        {"markdown.link", mk(0, 0, bblue)},
        {"markdown.link_url", mk(0x0008, 0, blue)},
        {"markdown.s", mk(0x0020)},
        {"markdown.table.border", mk(0, 0, cyan)},
        {"markdown.table.header", mk(0, 0x0001, cyan)},
        {"markdown.kbd", mk(0x0001, 0, byellow)},
        {"iso8601.date", mk(0, 0, blue)},
        {"iso8601.time", mk(0, 0, magenta)},
        {"iso8601.timezone", mk(0, 0, yellow)},
    };
    return styles;
}

std::string Theme::config() const {
    std::string out = "[styles]\n";
    bool first = true;
    for (const auto& [name, style] : styles_) {
        if (!first) out += "\n";
        first = false;
        out += name;
        out += " = ";
        out += svg::py_repr_style(style);
    }
    return out;
}

Style Console::get_style(std::string_view name, std::string_view default_name) const {
    auto it = theme_stack_.back().find(std::string(name));
    if (it != theme_stack_.back().end())
        return it->second;
    try {
        return parse_style_def(name);
    } catch (const StyleSyntaxError& e) {
        // Python: MissingStyle(f"Failed to get style {name!r}; {error}")
        if (default_name.empty())
            throw MissingStyle("Failed to get style '" + std::string(name) +
                               "'; " + std::string(e.what()));
        return get_style(default_name, "");
    }
}

void Console::push_theme(const Theme& theme, bool inherit) {
    std::map<std::string, Style> entry =
        inherit ? theme_stack_.back() : std::map<std::string, Style>{};
    for (const auto& [k, v] : theme.styles()) entry[k] = v;
    theme_stack_.push_back(std::move(entry));
}

void Console::pop_theme() {
    if (theme_stack_.size() <= 1)
        throw std::runtime_error("unable to pop base theme");
    theme_stack_.pop_back();
}

ThemeScope Console::use_theme(const Theme& theme, bool inherit) {
    push_theme(theme, inherit);
    return ThemeScope(*this);
}

ThemeScope::~ThemeScope() {
    if (console_ != nullptr) console_->pop_theme();
}

namespace {

// Python rich.markup grammar (RE_TAGS = ((\\*)\[([a-z#/@][^[]*?)])]):
//   - A tag is: optional backslashes, '[', a FIRST character in [a-z#/@],
//     lazy content (no '['), ']'. A '[' that does not begin such a tag is a
//     literal bracket; ']' outside a tag is literal. (So "[[x]" yields a
//     literal first '[' plus tag "[x]" — there is no "[[" escape token.)
//   - k backslashes before a tag: floor(k/2) are emitted literally; an odd
//     k then escapes the tag — the bracket group is emitted as literal text
//     and the odd backslash is CONSUMED (Python: divmod(len, 2)); an even k
//     parses the tag normally. A backslash run before a bracket that does
//     not begin a tag: k-1 backslashes stay literal and the final "\["
//     collapses to a literal "[" (Python plain-text "\\[" replace).
//   - Open tags: unknown names resolve to an EMPTY style — the delimiters are
//     consumed either way (Python Style.normalize is forgiving).
//   - Close '[/name]' pops the matching open tag (searched from the top,
//     aliases canonicalized; tags opened after it stay open — Python
//     pop_style semantics); '[/]' pops the innermost. Python raises
//     MarkupError on mismatch/empty stack; this port matches.

bool is_tag_start(char c) {
    return (c >= 'a' && c <= 'z') || c == '#' || c == '/' || c == '@';
}

// Python str(Style.parse(tag)) normalization for close-tag matching:
// attributes canonicalized (b→bold, i→italic, u→underline, d→dim, r→reverse,
// c→conceal, s→strike, o→overline, uu→underline2) and reordered into
// STYLE_ATTRIBUTES bit order, then the color word (verbatim), then "on X".
// If any word is unknown, Style.parse fails and normalize falls back to
// tag.strip().lower().
std::string lower_all(std::string_view sv) {
    std::string out(sv);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string canon_tag_name(std::string_view tag) {
    static const char* kCanonOrder[] = {
        "bold", "dim", "italic", "underline", "blink", "blink2", "reverse",
        "conceal", "strike", "underline2", "frame", "encircle", "overline",
    };
    auto alias = [](std::string_view w) -> std::string_view {
        if (w == "b") return "bold";
        if (w == "i") return "italic";
        if (w == "u") return "underline";
        if (w == "d") return "dim";
        if (w == "r") return "reverse";
        if (w == "c") return "conceal";
        if (w == "s") return "strike";
        if (w == "o") return "overline";
        if (w == "uu") return "underline2";
        return w;
    };
    std::vector<std::string> attrs;  // canonical attribute names found
    std::string color, bg;
    size_t tstart = 0;
    while (tstart < tag.size()) {
        std::string_view word = next_tag_word(tag, tstart);
        std::string_view canon = alias(word);
        bool is_attr = false;
        for (const auto* name : kCanonOrder)
            if (canon == name) {
                if (std::find(attrs.begin(), attrs.end(), std::string(name)) == attrs.end())
                    attrs.push_back(name);
                is_attr = true;
                break;
            }
        if (is_attr) continue;
        if (word.size() > 3 && word.compare(0, 3, "on ") == 0)
            bg = std::string(word);  // last background wins
        else {
            Color tmp;
            if (parse_color_word(word, tmp)) color = std::string(word);  // last color wins
            else return lower_all(tag);  // Style.parse failure -> strip().lower()
        }
    }
    std::string out;
    for (const auto* name : kCanonOrder)  // attributes in canonical bit order
        if (std::find(attrs.begin(), attrs.end(), std::string(name)) != attrs.end()) {
            if (!out.empty()) out += ' ';
            out += name;
        }
    if (!color.empty()) {
        if (!out.empty()) out += ' ';
        out += color;
    }
    if (!bg.empty()) {
        if (!out.empty()) out += ' ';
        out += bg;
    }
    if (out.empty()) return lower_all(tag);
    return out;
}
} // namespace

// rich.markup.escape — faithful port of the rich 15.0.0 implementation:
//   re.sub(r"(\\*)(\[[a-z#/@][^[]*?\])", lambda m: m[1]*2 + "\\" + m[2], s)
//   if s.endswith("\\") and not s.endswith("\\\\"): s += "\\"
// A match is a run of 0+ backslashes directly before a "[..." bracket
// group whose first character starts a markup tag (a-z, '#', '/', '@')
// and which is closed by the leftmost ']' before any '['; the run is
// emitted twice (2n+1 backslashes in total) with the bracket group after
// it. Brackets that cannot open a tag (e.g. "[]", "[123]", "[ABC]") are
// left untouched. The trailing rule fires only for EXACTLY one trailing
// backslash (endswith("\\") && !endswith("\\\\")).
std::string markup_escape(std::string_view sv) {
    auto is_tag_first = [](char c) {
        return (c >= 'a' && c <= 'z') || c == '#' || c == '/' || c == '@';
    };
    std::string out;
    out.reserve(sv.size());
    size_t i = 0;
    while (i < sv.size()) {
        if (sv[i] == '[' && i + 1 < sv.size() && is_tag_first(sv[i + 1])) {
            // Group 2: first char + lazy non-'[' run + ']'.
            size_t j = i + 2;
            while (j < sv.size() && sv[j] != '[' && sv[j] != ']') ++j;
            if (j < sv.size() && sv[j] == ']') {
                // Group 1: the maximal backslash run directly before the
                // match. It was already emitted once while scanning; the
                // replacement (group1*2 + '\\') adds one more copy + '\\'.
                size_t k = i;
                while (k > 0 && sv[k - 1] == '\\') --k;
                out.append(sv.substr(k, i - k));
                out += '\\';
                out.append(sv.substr(i, j + 1 - i));
                i = j + 1;
                continue;
            }
        }
        out += sv[i++];
    }
    // Trailing-backslash rule: exactly one trailing backslash gains one.
    if (!out.empty() && out.back() == '\\' &&
        (out.size() == 1 || out[out.size() - 2] != '\\'))
        out += '\\';
    return out;
}

std::vector<Segment> parse_markup(std::string_view sv, std::string_view style,
                                  bool emoji, std::string_view emoji_variant) {
    // Python markup.render: the base style under every span.
    const Style base_style = style.empty() ? Style{} : parse_style_def(style);
    const std::string variant =
        std::string(emoji_variant);  // "" | "text" | "emoji"
    auto repl = [&](std::string_view piece) -> std::string {
        if (!emoji) return std::string(piece);
        return variant.empty() ? emoji::replace(piece)
                               : emoji::replace(piece, variant);
    };
    struct Frame { Style style; std::string name; };
    std::vector<Segment> segments;
    std::vector<Frame> stack;
    stack.push_back({base_style, ""});

    // True when sv[b] begins a tag (with k backslashes before it at b-k):
    // tag-start char present, and a closing ']' before any '['.
    auto tag_bounds = [&](size_t b) -> size_t {
        // b points at '['
        if (b + 1 >= sv.size() || !is_tag_start(sv[b + 1])) return std::string_view::npos;
        const size_t close = sv.find(']', b + 2);
        const size_t next_open = sv.find('[', b + 2);
        if (close == std::string_view::npos) return std::string_view::npos;
        if (next_open != std::string_view::npos && next_open < close)
            return std::string_view::npos;
        return close;
    };

    auto apply_tag_open = [&](std::string_view tag) {
        // Python Tag: name, parameters = tag_text.partition("="); str(tag)
        // = "name" or "name parameters". Closing tags match by NAME (the
        // part before the first '='), and Style.parse sees the words.
        const size_t eq = tag.find('=');
        const std::string_view name_part =
            (eq == std::string_view::npos) ? tag : tag.substr(0, eq);
        std::string norm = std::string(tag);
        if (eq != std::string_view::npos) norm[eq] = ' ';
        // The whole tag "none" is the null style (no-op).
        size_t ts = 0, te = norm.size();
        while (ts < te && norm[ts] == ' ') ++ts;
        while (te > ts && norm[te - 1] == ' ') --te;
        if (te - ts == 4 && norm.compare(ts, 4, "none") == 0) {
            stack.push_back({stack.back().style, std::string(name_part)});
            return;
        }
        Style next_st = stack.back().style;
        std::string frame_name;  // Python closes by tag NAME ("link")
        bool null_style = false;
        size_t tstart = 0;
        while (tstart < norm.size()) {
            std::string_view w = next_tag_word(norm, tstart);
            if (w == "link") {
                // Python Style.parse: link = next word; empty -> the whole
                // style fails (see below).
                std::string_view url = next_tag_word(norm, tstart);
                if (url.empty()) {
                    null_style = true;
                    break;
                }
                next_st.link = std::string(url);
                frame_name = "link";
                continue;
            }
            if (!apply_tag(w, next_st)) {
                // Python: markup span styles resolve via
                // console.get_style(style, default=Style.null()) — ANY
                // failing word nulls the WHOLE span style (no error).
                null_style = true;
                break;
            }
        }
        if (null_style) next_st = Style{};
        if (frame_name.empty()) frame_name = canon_tag_name(name_part);
        stack.push_back({next_st, frame_name});
    };
    auto apply_tag_close = [&](std::string_view tag, size_t tag_pos) {
        std::string_view name = tag.substr(1);
        const size_t eq = name.find('=');
        std::string_view bare = (eq != std::string_view::npos)
                                    ? name.substr(0, eq)
                                    : name;
        // Trim surrounding spaces (Python: style_name.strip()).
        while (!bare.empty() && bare.front() == ' ') bare.remove_prefix(1);
        while (!bare.empty() && bare.back() == ' ') bare.remove_suffix(1);
        if (bare.empty()) {
            if (stack.size() > 1)
                stack.pop_back();
            else
                // Python MarkupError: nothing to close.
                throw MarkupError("closing tag '[/]' at position " +
                                  std::to_string(tag_pos) +
                                  " has nothing to close");
            return;
        }
        const std::string want = canon_tag_name(bare);
        for (int i = static_cast<int>(stack.size()) - 1; i >= 1; --i) {
            if (stack[i].name == want) {
                // Python pop_style: remove ONLY the matched tag; tags opened
                // after it stay open (crossing closes are valid).
                stack.erase(stack.begin() + i);
                return;
            }
        }
        // Python MarkupError: the closing tag matches no open tag (C++ used
        // to pop one level leniently — inputs Python rejects).
        throw MarkupError("closing tag '[" + std::string(tag) + "]' at position " +
                          std::to_string(tag_pos) +
                          " doesn't match any open tag");
    };

    size_t pos = 0;
    while (pos < sv.size()) {
        // Literal chunk: run up to the next '[' or a backslash that directly
        // precedes a '[' (escapes must be decided together with the tag).
        size_t i = pos;
        while (i < sv.size() && sv[i] != '[' &&
               !(sv[i] == '\\' && i + 1 < sv.size() && sv[i + 1] == '['))
            ++i;
        if (i == pos) {
            if (i < sv.size() && sv[i] == '\\') {
                // Run of k backslashes before '[' at b = i + k.
                size_t k = 0;
                while (k < sv.size() - i && sv[i + k] == '\\') ++k;
                const size_t b = i + k;  // position of '['
                const size_t close = tag_bounds(b);
                if (close != std::string_view::npos) {
                    if (k % 2 == 1) {
                        // Escaped: floor(k/2) literal backslashes, then the
                        // bracket group as literal text; the odd backslash
                        // is consumed (Python: escaped = full_text[len:]).
                        if (k > 1)
                            segments.push_back(
                                {std::string(k / 2, '\\'), stack.back().style});
                        segments.push_back(
                            {repl(sv.substr(b, close + 1 - b)), stack.back().style});
                        pos = close + 1;
                        continue;
                    }
                    if (k > 1)
                        segments.push_back({std::string(k / 2, '\\'), stack.back().style});
                    std::string_view tag = sv.substr(b + 1, close - b - 1);
                    if (tag[0] == '/') apply_tag_close(tag, i);
                    else apply_tag_open(tag);
                    pos = close + 1;
                    continue;
                }
                // Not a tag: Python's plain-text replace("\[", "[") consumes
                // the final backslash of the run; k-1 remain literal.
                if (k > 1)
                    segments.push_back({std::string(k - 1, '\\'), stack.back().style});
                segments.push_back({"[", stack.back().style});
                pos = b + 1;
                continue;
            }
            // i at '[' (no preceding backslashes)
            const size_t close = tag_bounds(i);
            if (close != std::string_view::npos) {
                std::string_view tag = sv.substr(i + 1, close - i - 1);
                if (tag[0] == '/') apply_tag_close(tag, i);
                else apply_tag_open(tag);
                pos = close + 1;
                continue;
            }
            segments.push_back({"[", stack.back().style});
            ++pos;
            continue;
        }
        segments.push_back({repl(sv.substr(pos, i - pos)), stack.back().style});
        pos = i;
    }
    return segments;
}

} // namespace rich
