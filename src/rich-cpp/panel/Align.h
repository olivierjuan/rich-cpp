#pragma once
#include <rich_core.h>
#include <unicode/Unicode.h>
#include <algorithm>
#include <string>
#include <vector>

namespace rich::align {

enum class Justify { Left, Center, Right };
// Python VerticalAlignMethod = Literal["top", "middle", "bottom"].
enum class VAlign { None, Top, Middle, Bottom };

class Align {
public:
    // Python Align(renderable, align="left", style=None, *, vertical=None,
    // pad=True, width=None, height=None). style: resolved via
    // console.get_style (applied to the alignment padding and, when set,
    // applied over every rendered segment — Python's final
    // Segment.apply_style pass); width: 0 = fit to inner's measured width,
    // else clamp; height: 0 = fit to contents, else fixed (vertical blanks
    // fill the difference); vertical blanks use width (or the console width
    // when width is 0).
    Align(rich::AnyRenderable inner, Justify justify,
          std::string style = "", VAlign vertical = VAlign::None, bool pad = true,
          size_t width = 0, size_t height = 0)
        : inner_(std::move(inner)), justify_(justify), style_(std::move(style)),
          vertical_(vertical), pad_(pad), width_(width), height_(height) {}

    std::vector<rich::Segment> render(const rich::Console& con, const rich::Options& opt) const {
        auto [mw, mh] = inner_.measure(con, opt);
        (void)mh;
        size_t target = (width_ == 0) ? mw : std::min(mw, width_);

        // Render inner constrained to target width (mirrors Python Constrain inside Align).
        rich::Options inner_opt{.width = target};
        auto segs = inner_.render(con, inner_opt);

        // Split into lines; drop trailing empty line produced by final '\n'.
        std::vector<std::vector<rich::Segment>> lines;
        lines.emplace_back();
        for (const auto& s : segs) {
            size_t start = 0;
            while (start < s.text.size()) {
                size_t nl = s.text.find('\n', start);
                if (nl == std::string::npos) {
                    lines.back().push_back({s.text.substr(start), s.style});
                    break;
                } else {
                    lines.back().push_back({s.text.substr(start, nl - start), s.style});
                    lines.emplace_back();
                    start = nl + 1;
                }
            }
        }
        if (!lines.empty() && lines.back().empty()) lines.pop_back();
        if (lines.empty()) return {};

        // Normalize every line to the content width (Segment.set_shape parity).
        size_t line_w = 0;
        for (const auto& ln : lines) {
            size_t w = 0;
            for (const auto& seg : ln) w += visual_width(seg.text);
            line_w = std::max(line_w, w);
        }

        // Python: style = console.get_style(self.style) if self.style is not
        // None else None — the alignment padding is created with this style.
        const bool has_style = !style_.empty();
        const Style pad_style = has_style ? con.get_style(style_, "") : rich::detail::kNoneStyle();

        // Pad to console width per alignment (excess_space logic parity).
        size_t excess = (opt.width > line_w) ? (opt.width - line_w) : 0;
        size_t left_pad = 0, right_pad = 0;
        if (excess > 0) {
            switch (justify_) {
                case Justify::Left:   right_pad = pad_ ? excess : 0; break;
                case Justify::Center:
                    left_pad = excess / 2;
                    right_pad = pad_ ? excess - left_pad : 0;
                    break;
                case Justify::Right:  left_pad = excess; break;
            }
        }

        // Python Align: set_shape pads lines with style=None, the alignment
        // padding uses self.style (None by default) and every line — last
        // included — ends with Segment.line() (style=None).
        std::vector<rich::Segment> out;
        for (size_t i = 0; i < lines.size(); ++i) {
            if (left_pad) out.push_back({std::string(left_pad, ' '), pad_style});
            size_t printed = 0;
            for (const auto& seg : lines[i]) {
                printed += visual_width(seg.text);
                out.push_back(seg);
            }
            if (printed < line_w) out.push_back({std::string(line_w - printed, ' '), rich::detail::kNoneStyle()});
            if (right_pad) out.push_back({std::string(right_pad, ' '), pad_style});
            out.push_back({"\n", rich::detail::kNoneStyle()});
        }

        // Vertical alignment: Python
        //   blank_line = Segment(" " * (self.width or options.max_width) + "\n",
        //                        style) if self.pad else Segment("\n")
        //   vertical_height = self.height or options.height
        // The blank line is one segment (spaces + newline); the console's
        // split_and_crop_lines re-emits the '\n' as style=None, which the
        // final apply_style pass below reproduces.
        if (vertical_ != VAlign::None) {
            size_t vertical_height = (height_ > 0) ? height_ : opt.height;
            if (vertical_height > 0) {
                size_t h = lines.size();
                size_t top_space = 0, bottom_space = 0;
                if (vertical_ == VAlign::Top) {
                    bottom_space = (vertical_height > h) ? (vertical_height - h) : 0;
                } else if (vertical_ == VAlign::Middle) {
                    top_space = (vertical_height > h) ? (vertical_height - h) / 2 : 0;
                    bottom_space = (vertical_height > top_space + h)
                                       ? (vertical_height - top_space - h) : 0;
                } else {  // Bottom
                    top_space = (vertical_height > h) ? (vertical_height - h) : 0;
                }
                if (top_space > 0 || bottom_space > 0) {
                    std::vector<rich::Segment> all;
                    const size_t blank_w = (width_ > 0) ? width_ : opt.width;
                    for (size_t i = 0; i < top_space; ++i)
                        all.push_back({pad_ ? std::string(blank_w, ' ') + "\n" : std::string("\n"),
                                       pad_ ? pad_style : rich::detail::kNoneStyle()});
                    all.insert(all.end(), out.begin(), out.end());
                    for (size_t i = 0; i < bottom_space; ++i)
                        all.push_back({pad_ ? std::string(blank_w, ' ') + "\n" : std::string("\n"),
                                       pad_ ? pad_style : rich::detail::kNoneStyle()});
                    out = std::move(all);
                }
            }
        }

        // Python final pass: if self.style:
        //   iter_segments = Segment.apply_style(iter_segments, style) —
        // `style + segment.style` over every segment (None-style segments
        // take the base). The console's split_and_crop_lines then re-emits
        // each '\n' as a style=None segment; fold that in here.
        if (has_style) {
            const Style& base = pad_style;
            std::vector<rich::Segment> styled;
            styled.reserve(out.size() * 2);
            for (auto& seg : out) {
                size_t start = 0;
                for (;;) {
                    const size_t nl = seg.text.find('\n', start);
                    const bool last = (nl == std::string::npos);
                    const size_t len = last ? seg.text.size() - start : nl - start;
                    if (len > 0)
                        styled.push_back({seg.text.substr(start, len), base + seg.style});
                    if (last) break;
                    styled.push_back({"\n", rich::detail::kNoneStyle()});
                    start = nl + 1;
                }
            }
            out = std::move(styled);
        }
        return out;
    }

    std::pair<size_t, size_t> measure(const rich::Console& con, const rich::Options& opt) const {
        // Python __rich_measure__: Measurement.get(console, options,
        // self.renderable) — the child's measurement, always (an explicit
        // width does NOT clamp the measurement).
        return inner_.measure(con, opt);
    }

private:
    static size_t visual_width(std::string_view sv) {
        return unicode::string_cell_len(sv);
    }

    rich::AnyRenderable inner_;
    Justify justify_;
    std::string style_;
    VAlign vertical_;
    bool pad_;
    size_t width_;
    size_t height_;
};

// Python rich.align.VerticalCenter (deprecated in Python 15.0.0 but still
// public): vertically centers a renderable in the available height — the
// height comes from options.height, falling back to the console height.
// Blank lines are `width` spaces (the content's rendered width, not the
// console width) + a plain newline; the style applies to the blanks only
// (no final apply_style pass, unlike Align).
struct VerticalCenter {
    rich::AnyRenderable inner;
    std::string style_name;  // resolved via console.get_style; "" = None
};
inline std::vector<rich::Segment> render_item(const VerticalCenter& vc,
                                              const rich::Console& con,
                                              const rich::Options& opt) {
    const Style style = vc.style_name.empty() ? rich::detail::kNoneStyle()
                                              : con.get_style(vc.style_name, "");
    // Python: lines = console.render_lines(renderable, options.update(height=None), pad=False)
    rich::Options lines_opt{.width = opt.width, .height = 0};
    auto lines = con.render_lines({vc.inner}, lines_opt, nullptr, /*pad=*/false);

    size_t width = 0;
    for (const auto& ln : lines)
        for (const auto& seg : ln) width = std::max(width, unicode::string_cell_len(seg.text));

    // Python: height = options.height or options.size.height
    size_t height = (opt.height > 0) ? opt.height : con.height();
    size_t n = lines.size();
    size_t top_space = (height > n) ? (height - n) / 2 : 0;
    size_t bottom_space = (height > top_space + n) ? (height - top_space - n) : 0;

    std::vector<rich::Segment> out;
    for (size_t i = 0; i < top_space; ++i) {
        out.push_back({std::string(width, ' '), style});
        out.push_back({"\n", rich::detail::kNoneStyle()});
    }
    for (const auto& ln : lines) {
        for (const auto& seg : ln) out.push_back(seg);
        out.push_back({"\n", rich::detail::kNoneStyle()});
    }
    for (size_t i = 0; i < bottom_space; ++i) {
        out.push_back({std::string(width, ' '), style});
        out.push_back({"\n", rich::detail::kNoneStyle()});
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const VerticalCenter& vc,
                                              const rich::Console& con,
                                              const rich::Options& opt) {
    // Python: child measurement (Measurement.get on self.renderable).
    return vc.inner.measure(con, opt);
}

inline std::vector<rich::Segment> render_item(const Align& a, const rich::Console& c, const rich::Options& o) {
    return a.render(c, o);
}
inline std::pair<size_t, size_t> measure_item(const Align& a, const rich::Console& c, const rich::Options& o) {
    return a.measure(c, o);
}

// Factory for operator| composition
inline auto align(Justify justify, size_t width = 0, bool pad = true) {
    return [justify, width, pad](rich::AnyRenderable inner) {
        return rich::AnyRenderable(Align(std::move(inner), justify, "", VAlign::None,
                                         pad, width));
    };
}

} // namespace rich::align
