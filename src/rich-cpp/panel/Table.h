// panel/Table.h
//
// rich.table.Table port (rich 15.0.0) — advanced parameters.
//
// Semantics are a 1:1 port of rich/table.py (15.0.0):
//   - Column defaults (add_column): justify="left", vertical="top",
//     overflow="ellipsis", width/min_width/max_width/ratio=None, no_wrap=False,
//     style/header_style/footer_style=None (""), highlight falls back to the
//     table's highlight.
//   - _calculate_column_widths: natural widths (range.maximum or 1); when
//     expand and any flexible column has a ratio, flexible columns get
//     ratio_distribute(max_width - fixed_sum, ratios, flex_minimum) with
//     flex_minimum = (width or 1) + padding; a table wider than the console is
//     shrunk by _collapse_widths (wrapable columns only — width None and not
//     no_wrap — widest first, reduction capped by the gap to the second
//     widest), then a last-resort even ratio_reduce (Python round() is
//     half-to-even — computed exactly with integer math), then columns are
//     re-measured at the new widths. If (expand and table < max) or
//     (min_width and table < min_width - extra_width), the remaining space is
//     distributed proportionally to the current widths.
//   - Cells render through Console.render_lines at (width - left - right)
//     with the column justify/overflow/no_wrap and the cell+row style;
//     per-cell Padding (get_padding collapse/pad_edge rules) wraps them;
//     vertical alignment top/middle/bottom (header forced bottom, footer
//     forced top) pads with blank lines in the same style; set_shape is a
//     no-op because row height always equals max cell height.
//   - Box rows: first row -> head_* glyphs (with show_header=False the
//     plain-headed box is used, so first row shows mid_* glyphs), last row ->
//     foot_* glyphs, middle rows -> mid_*; "head" separator after the header
//     row, "foot" separator before the footer row; a "row" separator per
//     show_lines/leading/end_section; a "mid" separator = mid_left + spaces +
//     mid_vertical + ... (no horizontal glyph).
//   - A whitespace divider glyph is styled with the row background + border
//     style (box.get_row edge/show_edge rules otherwise).
//   - __rich_measure__: sum of per-column measurements at the calculated
//     widths + extra_width, clamped by min_width; maximum = width if set.
//
// Divergences from Python (documented):
//   - table/column highlight are accepted but the console highlighter is not
//     ported (no-op; Python oracle keeps the default False).
//   - safe_box / box.substitute (legacy_windows / ascii_only fallback boxes)
//     are not ported — the oracle console runs legacy_windows=False, where
//     Python's substitute is the identity.
//   - add_row cells are markup strings (Python also accepts arbitrary
//     renderables; a renderable's .vertical attribute is not modeled — the
//     column vertical is used).
//   - The C++ default box is ROUNDED (Python 15.0.0 default is HEAVY_HEAD);
//     oracles pin the box explicitly.
//   - table.style "" is the null style (Python default "none" resolves to the
//     null style as well).
//   - An empty table renders a single newline (Python parity); its measure is
//     (0, 0) (Python would compute (extra_width, 0) — a degenerate case).

#pragma once
#include <rich_core.h>
#include <box.h>
#include <unicode/Unicode.h>
#include <Text.h>
#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace rich::table {

// Python rich.text.JustifyMethod (cell justification).
enum class Justify { Left, Center, Right };
// Python rich.table Column.vertical ("top" / "middle" / "bottom").
enum class VerticalAlign { Top, Middle, Bottom };

// Python rich.table.Column (add_column kwargs, 15.0.0 defaults).
struct ColumnOptions {
    std::string header;
    std::string footer;
    Justify justify{Justify::Left};
    VerticalAlign vertical{VerticalAlign::Top};
    std::string overflow{"ellipsis"};  // Python add_column default
    std::string style{""};             // None -> ""
    std::string header_style{""};
    std::string footer_style{""};
    bool no_wrap{false};
    bool highlight{false};  // accepted; no console highlighter ported
    std::optional<size_t> width;
    std::optional<size_t> min_width;
    std::optional<size_t> max_width;
    std::optional<size_t> ratio;
};

// Python Table.__init__ parameters (15.0.0 defaults).
struct TableOptions {
    std::string title;
    box::Box box{box::ROUNDED};
    bool has_box{true};  // box=None -> false
    // Python Table.safe_box (default None): resolve against console.safe_box
    // for the legacy-Windows box substitution.
    std::optional<bool> safe_box;
    std::string caption;
    bool expand{false};
    bool show_header{true};
    bool show_footer{false};
    bool show_edge{true};
    bool show_lines{false};
    int leading{0};
    std::string style{""};  // "none" -> null style
    std::string header_style{"table.header"};
    std::string footer_style{"table.footer"};
    std::string border_style{""};
    std::string title_style{""};    // "" -> "table.title"
    std::string caption_style{""};  // "" -> "table.caption"
    Justify title_justify{Justify::Center};
    Justify caption_justify{Justify::Center};
    int padding_top{0};
    int padding_right{1};
    int padding_bottom{0};
    int padding_left{1};
    bool collapse_padding{false};
    bool pad_edge{true};
    std::optional<size_t> width;
    std::optional<size_t> min_width;
    bool highlight{false};  // accepted; no console highlighter ported
};

namespace detail {

// Exact ceil(a / b) for b > 0, signed (Python math.ceil on the quotient).
inline long long ceil_div(long long a, long long b) {
    return a >= 0 ? (a + b - 1) / b : a / b;
}

// Python math.round on the quotient a / b (b > 0) — half-to-even, exact.
inline long long bankers_round_div(long long a, long long b) {
    long long q = a / b;  // a, b > 0
    long long r = a % b;
    if (2 * r > b) ++q;
    else if (2 * r == b && (q % 2 != 0)) ++q;
    return q;
}

// Python rich._ratio.ratio_distribute: sequential — each slot takes
// max(minimum, ceil(ratio * remaining / total_ratio)) (minimum 0 when no
// minimums list; a slot with minimum 0 is excluded from the ratios).
inline std::vector<size_t> ratio_distribute(
    long long total, const std::vector<size_t>& ratios,
    const std::vector<long long>* minimums = nullptr) {
    size_t n = ratios.size();
    std::vector<long long> eff(n);
    long long total_ratio = 0;
    for (size_t i = 0; i < n; ++i) {
        long long min_v = minimums ? (*minimums)[i] : 0;
        eff[i] = (minimums && min_v == 0) ? 0 : static_cast<long long>(ratios[i]);
        total_ratio += eff[i];
    }
    std::vector<size_t> out(n, 0);
    long long remaining = total;
    for (size_t i = 0; i < n; ++i) {
        long long d;
        long long min_v = minimums ? static_cast<long long>((*minimums)[i]) : 0;
        if (total_ratio > 0)
            d = std::max(min_v, ceil_div(eff[i] * remaining, total_ratio));
        else
            d = remaining;
        if (d < 0) d = 0;  // unreachable in Python's call sites with totals >= 0
        out[i] = static_cast<size_t>(d);
        remaining -= d;
        total_ratio -= eff[i];
    }
    return out;
}

// Python rich._ratio.ratio_reduce: sequential — each slot shrinks by
// min(maximum, round(ratio * remaining / total_ratio)) (maximum 0 excludes
// the slot); returns values - distributed.
inline std::vector<long long> ratio_reduce(
    long long total, const std::vector<long long>& ratios,
    const std::vector<long long>& maximums, const std::vector<long long>& values) {
    size_t n = values.size();
    std::vector<long long> eff(n);
    long long total_ratio = 0;
    for (size_t i = 0; i < n; ++i) {
        eff[i] = (maximums[i] == 0) ? 0 : ratios[i];
        total_ratio += eff[i];
    }
    std::vector<long long> out(n);
    long long remaining = total;
    for (size_t i = 0; i < n; ++i) {
        if (eff[i] != 0 && total_ratio > 0) {
            long long d = std::min(maximums[i], bankers_round_div(eff[i] * remaining,
                                                                  total_ratio));
            out[i] = values[i] - d;
            remaining -= d;
            total_ratio -= eff[i];
        } else {
            out[i] = values[i];
        }
    }
    return out;
}

// Whitespace-only check (Python str.strip() == "" on the divider glyph).
inline bool is_blank(std::string_view s) {
    for (char c : s)
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r' && c != '\v' && c != '\f')
            return false;
    return true;
}

}  // namespace detail

class Table {
public:
    Table(TableOptions options = {}) : options_(std::move(options)) {}
    Table(std::string title) : options_{.title = std::move(title)} {}

    // Python Table.grid(*headers, ...): box=None, no padding, no
    // header/footer/edge lines, collapse_padding=True, pad_edge=False.
    static Table grid(std::initializer_list<std::string> headers) {
        TableOptions o;
        o.has_box = false;
        o.expand = false;
        o.show_header = false;
        o.show_footer = false;
        o.show_edge = false;
        o.show_lines = false;
        o.leading = 0;
        o.padding_top = o.padding_right = o.padding_bottom = o.padding_left = 0;
        o.collapse_padding = true;
        o.pad_edge = false;
        Table t(std::move(o));
        for (const auto& h : headers) t.add_column(ColumnOptions{.header = h});
        return t;
    }

    Table& add_column(const ColumnOptions& col) {
        cols_.push_back(col);
        return *this;
    }
    Table& add_column(ColumnOptions&& col) {
        cols_.push_back(std::move(col));
        return *this;
    }
    // Convenience forms. The style default is "" (Python add_column default
    // None) — the older "bold" default was never rendered.
    Table& add_column(std::string header, Justify justify = Justify::Left,
                      std::string style = "") {
        ColumnOptions c;
        c.header = std::move(header);
        c.justify = justify;
        c.style = std::move(style);
        cols_.push_back(std::move(c));
        return *this;
    }
    Table& add_column(std::string header, std::string footer,
                      Justify justify = Justify::Left, std::string style = "") {
        ColumnOptions c;
        c.header = std::move(header);
        c.footer = std::move(footer);
        c.justify = justify;
        c.style = std::move(style);
        cols_.push_back(std::move(c));
        return *this;
    }

    // Python add_row(*cells, style=None, end_section=False). Cells are markup
    // strings; a short row pads missing cells with "". A row longer than the
    // defined columns auto-creates the extra columns (backfilling existing
    // rows with empty cells), inheriting the table's highlight flag.
    Table& add_row(std::vector<std::string> cells, rich::Style row_style = {},
                   bool end_section = false) {
        if (cells.size() > cols_.size()) {
            const size_t old = cols_.size();
            cols_.resize(cells.size());
            for (size_t i = old; i < cols_.size(); ++i)
                cols_[i].highlight = options_.highlight;
            for (auto& r : rows_)
                r.cells.resize(cells.size());
        }
        rows_.push_back(Row{std::move(cells), row_style, end_section});
        return *this;
    }
    // Python add_section(): mark the last row as a section end.
    Table& add_section() {
        if (!rows_.empty()) rows_.back().end_section = true;
        return *this;
    }
    // Python row_styles (cyclic per data row).
    Table& row_styles(std::vector<rich::Style> styles) {
        row_styles_ = std::move(styles);
        return *this;
    }
    Table& caption(std::string c) {
        options_.caption = std::move(c);
        return *this;
    }
    Table& expand(bool e) {
        options_.expand = e;
        return *this;
    }
    Table& show_footer(bool s) {
        options_.show_footer = s;
        return *this;
    }
    Table& show_header(bool s) {
        options_.show_header = s;
        return *this;
    }
    Table& show_edge(bool s) {
        options_.show_edge = s;
        return *this;
    }
    Table& show_lines(bool s) {
        options_.show_lines = s;
        return *this;
    }
    Table& leading(int n) {
        options_.leading = n;
        return *this;
    }
    // Post-construction access (Python table.columns[i].justify = ...,
    // table.box = ..., table.width = ..., table.title = ... — table_movie).
    std::vector<ColumnOptions>& columns() { return cols_; }
    TableOptions& options() { return options_; }

    std::vector<rich::Segment> render(const rich::Console& con,
                                      const rich::Options& opt) const {
        std::vector<rich::Segment> out;
        const auto& none = rich::detail::kNoneStyle();
        if (cols_.empty()) {
            out.push_back({"\n", none});
            return out;
        }

        size_t max_width = (opt.width > 0) ? opt.width : 80;
        if (options_.width.has_value()) max_width = *options_.width;
        const size_t extra = extra_width();
        const size_t avail = (max_width > extra) ? max_width - extra : 0;
        auto widths = calc_widths(con, avail);
        const size_t table_width = std::accumulate(widths.begin(), widths.end(),
                                                   size_t{0}) + extra;

        const rich::Style table_style =
            con.get_style(options_.style.empty() ? "" : options_.style, "");
        const rich::Style border_style =
            table_style +
            con.get_style(options_.border_style.empty() ? "" : options_.border_style, "");

        // Title/caption: render_annotation (str -> markup Text, base style,
        // justify, rendered at table_width).
        auto annotation = [&](const std::string& text, const char* fallback,
                              Justify j) {
            auto t = rich::text::Text::from_markup(text);
            t.set_style(con.get_style(fallback, ""));
            t.set_justify(j == Justify::Left
                              ? rich::text::Justify::Left
                              : j == Justify::Right ? rich::text::Justify::Right
                                                   : rich::text::Justify::Center);
            auto segs = t.render(con, rich::Options{.width = table_width});
            out.insert(out.end(), segs.begin(), segs.end());
        };
        if (!options_.title.empty())
            annotation(options_.title,
                       options_.title_style.empty() ? "table.title"
                                                    : options_.title_style.c_str(),
                       options_.title_justify);

        // Per-column cell lists: (style, markup) — header (if shown), data
        // rows, footer (if shown).
        struct Cell {
            rich::Style style;
            std::string markup;
        };
        std::vector<std::vector<Cell>> col_cells(cols_.size());
        for (size_t ci = 0; ci < cols_.size(); ++ci) {
            if (options_.show_header)
                col_cells[ci].push_back(
                    {con.get_style(options_.header_style, "") +
                         con.get_style(cols_[ci].header_style, ""),
                     cols_[ci].header});
            for (const auto& r : rows_)
                col_cells[ci].push_back(
                    {con.get_style(cols_[ci].style, ""),
                     ci < r.cells.size() ? r.cells[ci] : std::string{}});
            if (options_.show_footer)
                col_cells[ci].push_back(
                    {con.get_style(options_.footer_style, "") +
                         con.get_style(cols_[ci].footer_style, ""),
                     cols_[ci].footer});
        }
        const size_t n_rows = col_cells[0].size();

        // Python _render: with show_header=False the box is replaced by
        // box.get_plain_headed_box() (PLAIN_HEADED_SUBSTITUTIONS maps the
        // five double-headed boxes to their plain variants; others are
        // identity). The substitute step (legacy Windows / ascii_only,
        // Box.substitute) runs before it, on the original box.
        const box::Box* sub_box =
            box::box_substitute(options_.box, con.legacy_windows(),
                                con.ascii_only(),
                                options_.safe_box.value_or(con.safe_box()));
        const box::Box* eff_box = sub_box;
        if (!options_.show_header) {
            if (*eff_box == box::HEAVY_HEAD ||
                *eff_box == box::SQUARE_DOUBLE_HEAD)
                eff_box = &box::SQUARE;
            else if (*eff_box == box::MINIMAL_DOUBLE_HEAD ||
                     *eff_box == box::MINIMAL_HEAVY_HEAD)
                eff_box = &box::MINIMAL;
            else if (*eff_box == box::ASCII_DOUBLE_HEAD)
                eff_box = &box::ASCII2;
        }
        const auto& bx = *eff_box;
        auto box_top = [&]() {
            std::string s;
            s += bx.top_left;
            for (size_t i = 0; i < widths.size(); ++i) {
                for (size_t k = 0; k < widths[i]; ++k) s += bx.top;
                if (i + 1 < widths.size()) s += bx.top_divider;
            }
            s += bx.top_right;
            return s;
        };
        auto box_bottom = [&]() {
            std::string s;
            s += bx.bottom_left;
            for (size_t i = 0; i < widths.size(); ++i) {
                for (size_t k = 0; k < widths[i]; ++k) s += bx.bottom;
                if (i + 1 < widths.size()) s += bx.bottom_divider;
            }
            s += bx.bottom_right;
            return s;
        };
        // box.get_row(widths, level, edge=show_edge): "mid" uses spaces as the
        // horizontal glyph.
        auto box_row = [&](const char* level) {
            const auto& b = bx;
            std::string_view l, h, x, r;
            if (level[0] == 'h') {
                l = b.head_row_left;
                h = b.head_row_horizontal;
                x = b.head_row_cross;
                r = b.head_row_right;
            } else if (level[0] == 'f') {
                l = b.foot_row_left;
                h = b.foot_row_horizontal;
                x = b.foot_row_cross;
                r = b.foot_row_right;
            } else if (level[0] == 'm') {
                l = b.mid_left;
                h = " ";
                x = b.mid_vertical;
                r = b.mid_right;
            } else {
                l = b.row_left;
                h = b.row_horizontal;
                x = b.row_cross;
                r = b.row_right;
            }
            std::string s;
            if (options_.show_edge) s += l;
            for (size_t i = 0; i < widths.size(); ++i) {
                for (size_t k = 0; k < widths[i]; ++k) s += h;
                if (i + 1 < widths.size()) s += x;
            }
            if (options_.show_edge) s += r;
            return s;
        };
        auto emit_border = [&](const std::string& line) {
            out.push_back({line + "\n", border_style});
        };
        // (left, right, vertical) edge glyph set for the row: first -> head,
        // last -> foot, else mid (of the effective box — the plain-headed
        // substitution above already handles show_header=False).
        auto edge_glyphs = [&](bool first, bool last) {
            const auto& b = bx;
            if (first)
                return std::tuple{b.head_left, b.head_right, b.head_vertical};
            if (last)
                return std::tuple{b.foot_left, b.foot_right, b.foot_vertical};
            return std::tuple{b.mid_left, b.mid_right, b.mid_vertical};
        };

        if (options_.has_box && options_.show_edge) emit_border(box_top());

        for (size_t k = 0; k < n_rows; ++k) {
            const bool first = (k == 0);
            const bool last = (k + 1 == n_rows);
            const bool header_row = first && options_.show_header;
            const bool footer_row = last && options_.show_footer;

            const Row* drow = nullptr;
            rich::Style row_style;
            if (!header_row && !footer_row) {
                const size_t ri = k - (options_.show_header ? 1 : 0);
                drow = &rows_[ri];
                if (!row_styles_.empty())
                    row_style = row_styles_[ri % row_styles_.size()];
                row_style = row_style + drow->style;
            }

            // Render each cell at the column width (inner width after
            // padding), then wrap with the per-cell padding.
            std::vector<std::vector<std::vector<rich::Segment>>> cells(cols_.size());
            size_t max_height = 1;
            for (size_t ci = 0; ci < cols_.size(); ++ci) {
                const auto& cell = col_cells[ci][k];
                const auto& col = cols_[ci];
                int top, right, bottom, left;
                get_padding(first, last, ci, top, right, bottom, left);
                const size_t w = widths[ci];
                const size_t lr = static_cast<size_t>(left + right);
                const size_t inner = (w >= lr) ? w - lr : 0;

                auto t = rich::text::Text::from_markup(cell.markup);
                t.set_justify(col.justify == Justify::Center
                                  ? rich::text::Justify::Center
                                  : col.justify == Justify::Right
                                        ? rich::text::Justify::Right
                                        : rich::text::Justify::Left);
                t.set_overflow(col.overflow == "crop"
                                   ? rich::Overflow::Crop
                                   : col.overflow == "ellipsis"
                                         ? rich::Overflow::Ellipsis
                                         : rich::Overflow::Fold);
                const rich::Style crs = cell.style + row_style;
                auto lines = con.render_lines(
                    {rich::AnyRenderable(t)},
                    rich::Options{.width = inner, .no_wrap = col.no_wrap}, &crs, true);

                std::vector<std::vector<rich::Segment>> padded;
                padded.reserve(lines.size() + static_cast<size_t>(top + bottom));
                for (int i = 0; i < top; ++i)
                    padded.push_back({{std::string(w, ' '), crs}});
                for (auto& line : lines) {
                    auto pl = std::move(line);
                    if (left > 0) pl.insert(pl.begin(), {std::string(left, ' '), crs});
                    if (right > 0) pl.push_back({std::string(right, ' '), crs});
                    padded.push_back(std::move(pl));
                }
                for (int i = 0; i < bottom; ++i)
                    padded.push_back({{std::string(w, ' '), crs}});
                max_height = std::max(max_height, padded.size());
                cells[ci] = std::move(padded);
            }

            // Vertical alignment (Segment.align_top/middle/bottom): blank
            // lines of width cells in the cell+row style.
            for (size_t ci = 0; ci < cols_.size(); ++ci) {
                const size_t extra_lines = max_height - cells[ci].size();
                if (extra_lines == 0) continue;
                auto va = cols_[ci].vertical;
                if (header_row) va = VerticalAlign::Bottom;
                else if (footer_row) va = VerticalAlign::Top;
                const rich::Style crs = col_cells[ci][k].style + row_style;
                const std::vector<rich::Segment> blank{
                    {std::string(widths[ci], ' '), crs}};
                const size_t top_b = va == VerticalAlign::Middle
                                         ? extra_lines / 2
                                         : (va == VerticalAlign::Bottom
                                                ? extra_lines
                                                : 0);
                std::vector<std::vector<rich::Segment>> out2;
                out2.reserve(max_height);
                for (size_t i = 0; i < top_b; ++i) out2.push_back(blank);
                out2.insert(out2.end(), cells[ci].begin(), cells[ci].end());
                for (size_t i = top_b; i < extra_lines; ++i) out2.push_back(blank);
                cells[ci] = std::move(out2);
            }

            if (options_.has_box) {
                if (last && options_.show_footer) emit_border(box_row("foot"));
                auto [gl, gr, gv] = edge_glyphs(first, last);
                const std::string div(gv);
                rich::Style div_style = border_style;
                if (detail::is_blank(gv)) {
                    rich::Style bg;
                    bg.bg_color = row_style.bg_color;
                    div_style = bg + border_style;
                }
                for (size_t ln = 0; ln < max_height; ++ln) {
                    if (options_.show_edge)
                        out.push_back({std::string(gl), border_style});
                    for (size_t ci = 0; ci < cells.size(); ++ci) {
                        const auto& line = cells[ci][ln];
                        out.insert(out.end(), line.begin(), line.end());
                        if (ci + 1 < cells.size())
                            out.push_back({div, div_style});
                    }
                    if (options_.show_edge)
                        out.push_back({std::string(gr), border_style});
                    out.push_back({"\n", none});
                }
            } else {
                for (size_t ln = 0; ln < max_height; ++ln) {
                    for (const auto& cl : cells) {
                        const auto& line = cl[ln];
                        out.insert(out.end(), line.begin(), line.end());
                    }
                    out.push_back({"\n", none});
                }
            }
            if (options_.has_box && first && options_.show_header)
                emit_border(box_row("head"));

            const bool end_section = drow && drow->end_section;
            if (options_.has_box &&
                (options_.show_lines || options_.leading > 0 || end_section)) {
                if (!last &&
                    !(options_.show_footer &&
                      k >= static_cast<long long>(n_rows) - 2) &&
                    !(options_.show_header && header_row)) {
                    if (options_.leading > 0) {
                        std::string s;
                        for (int i = 0; i < options_.leading; ++i)
                            s += box_row("mid");
                        emit_border(s);
                    } else {
                        emit_border(box_row("row"));
                    }
                }
            }
        }

        if (options_.has_box && options_.show_edge) emit_border(box_bottom());
        if (!options_.caption.empty())
            annotation(options_.caption,
                       options_.caption_style.empty() ? "table.caption"
                                                      : options_.caption_style.c_str(),
                       options_.caption_justify);
        return out;
    }

    // Python Table.__rich_measure__.
    std::pair<size_t, size_t> measure(const rich::Console& con,
                                      const rich::Options& opt) const {
        if (cols_.empty()) return {0, 0};
        size_t max_width = (opt.width > 0) ? opt.width : 80;
        if (options_.width.has_value()) max_width = *options_.width;
        const size_t extra = extra_width();
        const size_t avail = (max_width > extra) ? max_width - extra : 0;
        auto widths = calc_widths(con, avail);
        const size_t total =
            std::accumulate(widths.begin(), widths.end(), size_t{0});
        long long min_sum = 0, max_sum = 0;
        for (size_t i = 0; i < cols_.size(); ++i) {
            auto m = measure_col(con, total, i);
            min_sum += static_cast<long long>(m.first);
            max_sum += static_cast<long long>(m.second);
        }
        size_t minimum = static_cast<size_t>(min_sum) + extra;
        size_t maximum = options_.width.has_value()
                             ? *options_.width
                             : static_cast<size_t>(max_sum);
        if (options_.min_width.has_value())
            minimum = std::max(minimum, *options_.min_width);
        return {minimum, maximum};
    }

private:
    struct Row {
        std::vector<std::string> cells;
        rich::Style style;
        bool end_section{false};
    };

    // Python _extra_width: 2 when box+show_edge, plus one divider per gap.
    size_t extra_width() const {
        if (!options_.has_box || cols_.empty()) return 0;
        size_t w = options_.show_edge ? 2 : 0;
        w += cols_.size() - 1;
        return w;
    }

    // Python _get_padding_width (keeps the collapse_padding quirk: left=0,
    // right=abs(0-right)).
    size_t get_padding_width(size_t ci) const {
        int right = options_.padding_right, left = options_.padding_left;
        if (options_.collapse_padding) {
            left = 0;
            right = std::abs(0 - right);
        }
        if (!options_.pad_edge) {
            if (ci == 0) left = 0;
            if (ci + 1 == cols_.size()) right = 0;
        }
        return static_cast<size_t>(left + right);
    }

    // Python get_padding(first_row, last_row) closure: (top, right, bottom,
    // left) after collapse/pad_edge rules.
    void get_padding(bool first_row, bool last_row, size_t ci, int& top, int& right,
                     int& bottom, int& left) const {
        top = options_.padding_top;
        right = options_.padding_right;
        bottom = options_.padding_bottom;
        left = options_.padding_left;
        if (options_.collapse_padding) {
            if (ci > 0) left = std::max(0, left - right);
            if (!last_row) bottom = std::max(0, top - bottom);
        }
        if (!options_.pad_edge) {
            if (ci == 0) left = 0;
            if (ci + 1 == cols_.size()) right = 0;
            if (first_row) top = 0;
            if (last_row) bottom = 0;
        }
    }

    // Python _measure_column: fixed -> (w+pad, w+pad) clamped at max_width;
    // flexible -> per-cell (min+pad, max+pad clamped) over header/rows/footer,
    // then (max of mins or 1, max of maxs or max_width) clamped at max_width,
    // then clamped by [min_width+pad, max_width+pad].
    std::pair<size_t, size_t> measure_col(const rich::Console& con, size_t max_width,
                                          size_t ci) const {
        if (max_width < 1) return {0, 0};
        const auto& col = cols_[ci];
        const size_t pad = get_padding_width(ci);
        if (col.width.has_value()) {
            size_t w = std::min(*col.width + pad, max_width);
            return {w, w};
        }
        long long min_w = 0, max_w = 0;
        bool has_cell = false;
        auto cell_m = [&](const std::string& markup) {
            auto t = rich::text::Text::from_markup(markup);
            auto m = t.measure(con, rich::Options{});
            has_cell = true;
            min_w = std::max(min_w, static_cast<long long>(m.first) +
                                        static_cast<long long>(pad));
            max_w = std::max(
                max_w, std::min(static_cast<long long>(m.second) +
                                    static_cast<long long>(pad),
                                static_cast<long long>(max_width)));
        };
        if (options_.show_header) cell_m(col.header);
        for (const auto& r : rows_)
            if (ci < r.cells.size()) cell_m(r.cells[ci]);
        if (options_.show_footer) cell_m(col.footer);
        size_t mn = has_cell ? static_cast<size_t>(std::max(min_w, 0LL)) : 1;
        size_t mx = has_cell ? static_cast<size_t>(max_w) : max_width;
        // with_maximum(max_width): both min and max lowered.
        mn = std::min(mn, max_width);
        mx = std::min(mx, max_width);
        // Python Measurement.clamp(min_width+pad, max_width+pad) =
        // with_minimum then with_maximum: with_minimum raises BOTH min and
        // max to at least the bound; with_maximum lowers both.
        if (col.min_width.has_value()) {
            const size_t lo = *col.min_width + pad;
            mn = std::max(mn, lo);
            mx = std::max(mx, lo);
        }
        if (col.max_width.has_value()) {
            const size_t hi = *col.max_width + pad;
            mn = std::min(mn, hi);
            mx = std::min(mx, hi);
        }
        return {mn, mx};
    }

    // Python _collapse_widths: shrink the widest wrapable column(s) first,
    // each pass capped by the gap to the second-widest wrapable column.
    std::vector<size_t> collapse_widths(const std::vector<size_t>& widths,
                                        const std::vector<bool>& wrapable,
                                        size_t max_width) const {
        auto w = widths;
        long long total = std::accumulate(w.begin(), w.end(), 0LL);
        long long excess = total - static_cast<long long>(max_width);
        if (std::any_of(wrapable.begin(), wrapable.end(),
                        [](bool b) { return b; })) {
            while (total > 0 && excess > 0) {
                size_t max_column = 0;
                for (size_t i = 0; i < w.size(); ++i)
                    if (wrapable[i]) max_column = std::max(max_column, w[i]);
                size_t second_max = 0;
                for (size_t i = 0; i < w.size(); ++i)
                    if (wrapable[i] && w[i] != max_column)
                        second_max = std::max(second_max, w[i]);
                const long long diff =
                    static_cast<long long>(max_column) - second_max;
                std::vector<long long> ratios(w.size(), 0);
                for (size_t i = 0; i < w.size(); ++i)
                    if (wrapable[i] && w[i] == max_column) ratios[i] = 1;
                if (!std::any_of(ratios.begin(), ratios.end(),
                                 [](long long r) { return r != 0; }) ||
                    diff <= 0)
                    break;
                std::vector<long long> max_reduce(
                    w.size(), std::min(excess, diff));
                std::vector<long long> v(w.begin(), w.end());
                auto rr = detail::ratio_reduce(excess, ratios, max_reduce, v);
                for (size_t i = 0; i < w.size(); ++i)
                    w[i] = static_cast<size_t>(std::max(rr[i], 0LL));
                total = std::accumulate(w.begin(), w.end(), 0LL);
                excess = total - static_cast<long long>(max_width);
            }
        }
        return w;
    }

    // Python _calculate_column_widths (including the expand ratio branch,
    // the >max shrink + re-measure, and the min_width/expand padding).
    std::vector<size_t> calc_widths(const rich::Console& con,
                                    size_t max_width) const {
        const size_t n = cols_.size();
        std::vector<std::pair<size_t, size_t>> ranges(n);
        for (size_t i = 0; i < n; ++i) ranges[i] = measure_col(con, max_width, i);
        std::vector<size_t> widths(n, 1);
        for (size_t i = 0; i < n; ++i)
            widths[i] = ranges[i].second > 0 ? ranges[i].second : 1;

        const bool expand = options_.expand || options_.width.has_value();
        if (expand) {
            std::vector<size_t> ratios(n, 0);
            bool any_ratio = false;
            for (size_t i = 0; i < n; ++i)
                if (!cols_[i].width.has_value() && cols_[i].ratio.value_or(0) > 0) {
                    ratios[i] = cols_[i].ratio.value_or(0);
                    any_ratio = true;
                }
            if (any_ratio) {
                std::vector<long long> fixed(n, 0), flex_min(n, 0);
                long long fixed_sum = 0;
                for (size_t i = 0; i < n; ++i) {
                    if (cols_[i].width.has_value()) {
                        fixed[i] = static_cast<long long>(ranges[i].second);
                        fixed_sum += fixed[i];
                    } else {
                        flex_min[i] = 1 + static_cast<long long>(get_padding_width(i));
                    }
                }
                auto flex = detail::ratio_distribute(
                    static_cast<long long>(max_width) - fixed_sum, ratios, &flex_min);
                size_t fi = 0;
                for (size_t i = 0; i < n; ++i)
                    if (!cols_[i].width.has_value())
                        widths[i] =
                            static_cast<size_t>(fixed[i] + flex[fi++]);
            }
        }

        long long table_width =
            std::accumulate(widths.begin(), widths.end(), 0LL);
        if (table_width > static_cast<long long>(max_width)) {
            std::vector<bool> wrapable(n);
            for (size_t i = 0; i < n; ++i)
                wrapable[i] = !cols_[i].width.has_value() && !cols_[i].no_wrap;
            widths = collapse_widths(widths, wrapable, max_width);
            table_width = std::accumulate(widths.begin(), widths.end(), 0LL);
            if (table_width > static_cast<long long>(max_width)) {
                std::vector<long long> r(n, 1), v(widths.begin(), widths.end());
                auto rr = detail::ratio_reduce(
                    table_width - static_cast<long long>(max_width), r, v, v);
                for (size_t i = 0; i < n; ++i)
                    widths[i] = static_cast<size_t>(std::max(rr[i], 0LL));
                table_width = std::accumulate(widths.begin(), widths.end(), 0LL);
            }
            // Re-measure at the shrunk widths (Python uses range.maximum or
            // 0 — columns may legitimately become width 0 here).
            for (size_t i = 0; i < n; ++i)
                widths[i] = measure_col(con, widths[i], i).second;
            // table_width is intentionally the pre-re-measure total
            // (Python parity: the variable is not updated after re-measure).
        }

        if ((table_width < static_cast<long long>(max_width) && expand) ||
            (options_.min_width.has_value() &&
             table_width <
                 static_cast<long long>(*options_.min_width) -
                     static_cast<long long>(extra_width()))) {
            const long long target =
                options_.min_width.has_value()
                    ? std::min(static_cast<long long>(*options_.min_width) -
                                   static_cast<long long>(extra_width()),
                               static_cast<long long>(max_width))
                    : static_cast<long long>(max_width);
            if (target > table_width) {
                auto pads = detail::ratio_distribute(target - table_width, widths,
                                                     nullptr);
                for (size_t i = 0; i < n; ++i) widths[i] += pads[i];
            }
        }
        return widths;
    }

    TableOptions options_;
    std::vector<ColumnOptions> cols_;
    std::vector<Row> rows_;
    std::vector<rich::Style> row_styles_;
};

inline std::vector<rich::Segment> render_item(const Table& t, const rich::Console& c,
                                              const rich::Options& o) {
    return t.render(c, o);
}
inline std::pair<size_t, size_t> measure_item(const Table& t, const rich::Console& c,
                                              const rich::Options& o) {
    return t.measure(c, o);
}

}  // namespace rich::table
