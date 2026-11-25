#pragma once
#include <rich_core.h>

namespace rich::decorator {

// Python rich.padding.Padding (expand=True, style="none"):
//   - top/bottom padding = blank lines of the full (expanded) width,
//   - left/right padding = padded spaces prepended/appended to EVERY line,
//   - the inner renders at width - left - right, each line padded to that
//     width (console.render_lines, pad=True).
// pad_tb/pad_lr split the Python 2-tuple pad form ((2, 4) = top/bottom 2,
// left/right 4); `style` (resolved via console.get_style, "" = "none") tints
// the padding area like Python's Padding(style=...).
class Padding {
public:
    Padding(rich::AnyRenderable inner, size_t padding, std::string style = "")
        : Padding(std::move(inner), padding, padding, std::move(style)) {}

    Padding(rich::AnyRenderable inner, size_t pad_tb, size_t pad_lr,
            std::string style = "")
        : inner_(std::move(inner)), pad_tb_(pad_tb), pad_lr_(pad_lr),
          style_(std::move(style)) {}

    std::vector<rich::Segment> render(const rich::Console& con, const rich::Options& opt) const {
        const size_t width = (opt.width > 0) ? opt.width : 80;
        const size_t inner_w = (width >= 2 * pad_lr_) ? (width - 2 * pad_lr_) : 0;
        rich::Style pad_style = style_.empty() ? rich::Style{} : con.get_style(style_, "");
        const Options inner_opt{.width = inner_w};
        std::vector<rich::AnyRenderable> rables{inner_};
        auto lines = con.render_lines(rables, inner_opt, nullptr, true);
        std::vector<rich::Segment> out;
        for (size_t i = 0; i < pad_tb_; ++i)
            out.push_back({std::string(width, ' ') + "\n", pad_style});
        for (auto& line : lines) {
            if (pad_lr_ > 0) out.push_back({std::string(pad_lr_, ' '), pad_style});
            for (auto& s : line) out.push_back(std::move(s));
            if (pad_lr_ > 0) out.push_back({std::string(pad_lr_, ' '), pad_style});
            out.push_back({"\n", rich::detail::kNoneStyle()});
        }
        for (size_t i = 0; i < pad_tb_; ++i)
            out.push_back({std::string(width, ' ') + "\n", pad_style});
        return out;
    }

    // Python __rich_measure__: (min,max) + left+right, capped by max_width;
    // height unchanged.
    std::pair<size_t, size_t> measure(const rich::Console& con, const rich::Options& opt) const {
        // Pair is {min, max} widths; inner max is carried in the second slot.
        auto [mn, mx] = inner_.measure(con, opt);
        mn += 2 * pad_lr_;
        mx += 2 * pad_lr_;
        if (opt.width > 0) {
            mn = std::min(mn, opt.width);  // Python: .with_maximum(max_width)
            mx = std::min(mx, opt.width);
        }
        return {mn, mx};
    }

private:
    rich::AnyRenderable inner_;
    size_t pad_tb_{0};
    size_t pad_lr_{0};
    std::string style_;
};

inline std::vector<rich::Segment> render_item(const Padding& p, const rich::Console& c, const rich::Options& o) {
    return p.render(c, o);
}
inline std::pair<size_t, size_t> measure_item(const Padding& p, const rich::Console& c, const rich::Options& o) {
    return p.measure(c, o);
}

// Factory for operator|
inline auto pad(size_t padding) {
    return [padding](rich::AnyRenderable inner) {
        return rich::AnyRenderable(Padding(std::move(inner), padding));
    };
}

} // namespace rich::decorator
