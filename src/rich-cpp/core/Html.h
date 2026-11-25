#pragma once
// HTML export (port of Python Rich's Console.export_html).
//
// Mirrors rich/_export_format.py CONSOLE_HTML_FORMAT and the rendering in
// console.py::export_html:
//   - TerminalTheme palette (default: DEFAULT_TERMINAL_THEME, bg #ffffff,
//     fg #000000, 16 ansi colors — see TerminalTheme.h).
//   - Segment.simplify (merge contiguous equal-style segments) then
//     Segment.filter_control (no control segments are produced here).
//   - html.escape(text, quote=True).
//   - A style is only wrapped when it is truthy (Python Style.__bool__:
//     attributes/colors/LINK). Link styles render as <a href="..."> (inline
//     mode: the span wraps the anchor; class mode: the anchor replaces the
//     span and still takes its rN class).
//   - Non-inline: per-rule CSS classes r1..rN (numbered by first appearance);
//     empty rules (link-only styles) are assigned a number but omitted from
//     the stylesheet.
#include <rich_core.h>
#include "Svg.h"
#include "TerminalTheme.h"

#include <string>
#include <utility>
#include <vector>

namespace rich::html {

using svg::Triplet;
using svg::hex;
using terminal_theme::TerminalTheme;

// ── theme access (theme defaults to DEFAULT_TERMINAL_THEME) ─────────────────
inline const TerminalTheme* theme_or_default(const TerminalTheme* theme) {
    return theme != nullptr ? theme : &terminal_theme::kDefaultTerminalTheme();
}
inline const std::vector<Triplet>& theme_ansi(const TerminalTheme* theme) {
    return theme_or_default(theme)->ansi_colors.colors();
}
inline const Triplet& theme_background(const TerminalTheme* theme) {
    return theme_or_default(theme)->background_color;
}
inline const Triplet& theme_foreground(const TerminalTheme* theme) {
    return theme_or_default(theme)->foreground_color;
}

// SGR canonical foreground code (30..37 / 90..97) -> theme palette index
// 0..15; background colors store the same canonical fg code (the +10 bg
// offset is applied at render time).
inline int sgr_index(uint8_t ansi, bool foreground) {
    (void)foreground;
    int idx = (ansi >= 90 && ansi <= 97) ? ansi - 90 : ansi - 30;
    if (idx < 0 || idx > 15) idx = 7;
    return idx;
}

inline Triplet truecolor(const Color& c, bool foreground,
                         const TerminalTheme* theme) {
    if (c.type == Color::Type::Rgb) return {c.r, c.g, c.b};
    if (c.type == Color::Type::Standard)
        return theme_ansi(theme)[sgr_index(c.ansi, foreground)];
    if (c.type == Color::Type::Charcoal) {
        int r, g, b;
        Color::charcoal_rgb(c.ansi, r, g, b);
        return {static_cast<uint8_t>(r), static_cast<uint8_t>(g),
                static_cast<uint8_t>(b)};
    }
    return foreground ? theme_foreground(theme) : theme_background(theme);
}

// Python blend_rgb(c1, c2, 0.5): int(r1 + (r2-r1)*0.5) per channel.
// Truncation must apply to the SUM, not to (r2-r1)*0.5 — int() truncates
// toward zero, so int(188) + int(-81.5) = 107 != int(106.5) = 106.
inline Triplet blend(const Triplet& a, const Triplet& b) {
    auto mix = [](uint8_t r1, uint8_t r2) -> uint8_t {
        return static_cast<uint8_t>(
            static_cast<int>(static_cast<double>(r1) +
                             (static_cast<double>(r2) - r1) * 0.5));
    };
    return {mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b)};
}

// Python Style.__bool__: false only for the null style (no attributes,
// colors, or links).
inline bool is_plain_style(const Style& st) { return !st.truthy(); }

// Python Style.get_html_style(theme).
inline std::string get_html_style(const Style& st, const TerminalTheme* theme) {
    std::vector<std::string> css;
    Color color = st.color;
    Color bgcolor = st.bg_color;
    if (st.reverse) std::swap(color, bgcolor);

    bool has_color = (color.type != Color::Type::None);
    Triplet fg_triplet;
    if (st.dim) {
        Triplet base = has_color ? truecolor(color, true, theme)
                                 : theme_foreground(theme);
        fg_triplet = blend(base, theme_background(theme));
        has_color = true;
    }
    if (has_color) {
        if (!st.dim) fg_triplet = truecolor(color, true, theme);
        std::string h = hex(fg_triplet);
        css.push_back("color: " + h);
        css.push_back("text-decoration-color: " + h);
    }
    if (bgcolor.type != Color::Type::None) {
        css.push_back("background-color: " + hex(truecolor(bgcolor, false, theme)));
    }
    if (st.bold) css.push_back("font-weight: bold");
    if (st.italic) css.push_back("font-style: italic");
    if (st.underline) css.push_back("text-decoration: underline");
    if (st.strike) css.push_back("text-decoration: line-through");
    if (st.overline) css.push_back("text-decoration: overline");

    std::string out;
    for (size_t i = 0; i < css.size(); ++i) {
        if (i) out += "; ";
        out += css[i];
    }
    return out;
}

// Python html.escape(text, quote=True): & first, then < > " '.
inline std::string escape_html(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char ch : s) {
        switch (ch) {
        case '&':  out += "&amp;"; break;
        case '<':  out += "&lt;"; break;
        case '>':  out += "&gt;"; break;
        case '"':  out += "&quot;"; break;
        case '\'': out += "&#x27;"; break;
        default:   out += ch;
        }
    }
    return out;
}

// Python Segment.simplify: merge contiguous same-style segments.
inline std::vector<Segment> simplify_segments(const std::vector<Segment>& segs) {
    std::vector<Segment> out;
    out.reserve(segs.size());
    for (const auto& s : segs) {
        if (!out.empty() && out.back().style == s.style)
            out.back().text += s.text;
        else
            out.push_back(s);
    }
    return out;
}

// rich/_export_format.py CONSOLE_HTML_FORMAT (verbatim; fields: stylesheet,
// foreground, background, code).
inline const std::string& html_code_format_default() {
    static const std::string tpl =
        "<!DOCTYPE html>\n"
        "<html>\n"
        "<head>\n"
        "<meta charset=\"UTF-8\">\n"
        "<style>\n"
        "{stylesheet}\n"
        "body {{\n"
        "    color: {foreground};\n"
        "    background-color: {background};\n"
        "}}\n"
        "</style>\n"
        "</head>\n"
        "<body>\n"
        "    <pre style=\"font-family:Menlo,'DejaVu Sans Mono',consolas,'Courier New',monospace\">"
        "<code style=\"font-family:inherit\">{code}</code></pre>\n"
        "</body>\n"
        "</html>\n";
    return tpl;
}

inline std::string render_html(const std::vector<Segment>& record_segs,
                               bool inline_styles, const TerminalTheme* theme,
                               const std::string& code_format) {
    auto segs = simplify_segments(record_segs);
    std::vector<std::string> fragments;
    fragments.reserve(segs.size());
    std::string stylesheet;

    if (inline_styles) {
        for (const auto& s : segs) {
            std::string text = escape_html(s.text);
            if (!is_plain_style(s.style)) {
                const std::string rule = get_html_style(s.style, theme);
                if (!s.style.link.empty())
                    text = "<a href=\"" + s.style.link + "\">" + text + "</a>";
                text = rule.empty() ? text
                                    : "<span style=\"" + rule + "\">" + text + "</span>";
            }
            fragments.push_back(std::move(text));
        }
    } else {
        // Ordered unique rules -> class number (first appearance wins).
        std::vector<std::pair<std::string, int>> styles;
        for (const auto& s : segs) {
            std::string text = escape_html(s.text);
            if (!is_plain_style(s.style)) {
                const std::string rule = get_html_style(s.style, theme);
                int num = 0;
                for (const auto& [r, n] : styles)
                    if (r == rule) { num = n; break; }
                if (num == 0) {
                    num = static_cast<int>(styles.size()) + 1;
                    styles.emplace_back(rule, num);
                }
                if (!s.style.link.empty())
                    text = "<a class=\"r" + std::to_string(num) +
                           "\" href=\"" + s.style.link + "\">" + text + "</a>";
                else
                    text = "<span class=\"r" + std::to_string(num) + "\">" + text + "</span>";
            }
            fragments.push_back(std::move(text));
        }
        for (const auto& [rule, num] : styles) {
            if (!rule.empty()) {
                if (!stylesheet.empty()) stylesheet += "\n";
                stylesheet += ".r" + std::to_string(num) + " {" + rule + "}";
            }
        }
    }

    std::string code;
    for (const auto& f : fragments) code += f;

    const std::string& tpl = code_format.empty() ? html_code_format_default()
                                                 : code_format;
    const std::string fg_hex = hex(theme_foreground(theme));
    const std::string bg_hex = hex(theme_background(theme));
    return svg::format_code_format(
        tpl, {{"code", code}, {"stylesheet", stylesheet},
              {"foreground", fg_hex}, {"background", bg_hex}});
}

} // namespace rich::html
