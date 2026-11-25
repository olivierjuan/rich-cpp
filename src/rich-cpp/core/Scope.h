#pragma once
// Port of rich.scope.render_scope: a Panel.fit(border_style="scope.border",
// padding=(0,1)) around a two-column Table.grid(padding=(0,1),
// expand=False) of "key = value" rows — key column right-justified
// (key cell = key text + " =", styles scope.key / scope.key.special and
// scope.equals; dunder keys first, then alphabetical), value column
// left-justified, the grid's single padding space between columns.
//
// Column widths: key_w = max cell width of `key + " ="`; val_w = the
// maximum of the value renderables' measurements at the panel width (the
// grid table sizes columns from Measurement.get — a renderable without
// __rich_measure__ measures (0, max_width) and stretches the column, as in
// Python). The layout is computed once per outer width and cached so the
// panel's probe render and content render agree (Python computes the
// column widths a single time at the panel options).
//
// C++ difference: Python's render_scope Pretty-prints the values itself;
// C++ callers supply the value renderables (typically rich::pretty::pretty(v)).
#include <rich_core.h>
#include <unicode/Unicode.h>
#include "../panel/Panel.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace rich {

namespace scope_detail {

// Raw scope-table rows (each row a flat segment list, no trailing newline).
struct ScopeTable {
    std::vector<std::vector<rich::Segment>> rows;
};
inline std::vector<rich::Segment> render_item(const ScopeTable& t, const rich::Console&,
                                              const rich::Options&) {
    std::vector<rich::Segment> out;
    for (const auto& row : t.rows) {
        for (const auto& seg : row)
            if (!seg.text.empty()) out.push_back(seg);
        out.push_back({"\n", rich::detail::kNoneStyle()});
    }
    return out;
}
inline std::pair<size_t, size_t> measure_item(const ScopeTable& t, const rich::Console&,
                                              const rich::Options&) {
    // {min_width, max_width} convention — the pre-laid-out rows have a
    // fixed width (longest line).
    size_t w = 0;
    for (const auto& row : t.rows) {
        size_t rw = 0;
        for (const auto& seg : row) rw += unicode::string_cell_len(seg.text);
        w = std::max(w, rw);
    }
    return {w, w};
}

inline std::string lower(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (const char c : s) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

}  // namespace scope_detail

// Python render_scope(scope, *, title=None, sort_keys=True, ...): non-dunder
// keys first, then dunders, each group case-insensitive alphabetical (stable).
struct ScopeRenderable {
    std::vector<std::pair<std::string, AnyRenderable>> items;
    std::string title;  // markup (e.g. "[i]locals")

    // Layout cache: (outer width, layout). The Panel probes the inner at the
    // outer width, then re-renders it at the content width; recomputing the
    // value column from the content width could change it (Python computes
    // column widths once, at the panel options), so the first computation at
    // a given width is reused for the content pass.
    struct Layout {
        size_t key_w{0};
        size_t val_w{0};
        std::vector<std::vector<std::vector<rich::Segment>>> value_lines;  // per item
    };
    mutable std::shared_ptr<std::pair<size_t, Layout>> cached;
};
inline std::vector<rich::Segment> render_item(const ScopeRenderable& sc, const rich::Console& con,
                                              const rich::Options& opt) {
    const size_t W = (opt.width > 0) ? opt.width : 80;

    auto get_layout = [&]() -> const ScopeRenderable::Layout& {
        if (sc.cached && sc.cached->first == W) return sc.cached->second;
        ScopeRenderable::Layout L;
        for (const auto& [k, v] : sc.items)
            L.key_w = std::max(L.key_w, unicode::string_cell_len(k) + 2);  // key + " ="
        for (const auto& [k, v] : sc.items) {
            auto m = v.measure(con, rich::Options{.width = W});
            L.val_w = std::max(L.val_w, m.second);
        }
        L.value_lines.reserve(sc.items.size());
        for (const auto& [k, v] : sc.items) {
            std::vector<std::vector<rich::Segment>> lines;
            if (L.val_w > 0) {
                auto vsegs = v.render(con, rich::Options{.width = L.val_w});
                lines.emplace_back();
                for (const auto& s : vsegs) {
                    size_t start = 0;
                    while (start < s.text.size()) {
                        size_t nl = s.text.find('\n', start);
                        if (nl == std::string::npos) {
                            lines.back().push_back({s.text.substr(start), s.style});
                            break;
                        }
                        if (nl - start > 0)
                            lines.back().push_back({s.text.substr(start, nl - start), s.style});
                        lines.emplace_back();
                        start = nl + 1;
                    }
                }
                if (!lines.empty() && lines.back().empty()) lines.pop_back();
            }
            L.value_lines.push_back(std::move(lines));
        }
        sc.cached = std::make_shared<std::pair<size_t, ScopeRenderable::Layout>>(W, std::move(L));
        return sc.cached->second;
    };
    const auto& L = get_layout();

    // Assemble the grid rows: right_justify(key, key_w) + " " +
    // left_justify(value line, val_w) (continuation lines use a blank key).
    auto right_justify = [&](std::vector<rich::Segment> segs, size_t w) {
        size_t cw = 0;
        for (auto& s : segs) cw += unicode::string_cell_len(s.text);
        if (cw < w) segs.insert(segs.begin(), {std::string(w - cw, ' '), rich::detail::kNoneStyle()});
        return segs;
    };
    std::vector<std::vector<rich::Segment>> rows;
    for (size_t i = 0; i < sc.items.size(); ++i) {
        const auto& [k, v] = sc.items[i];
        (void)v;
        const std::string key_style = k.rfind("__", 0) == 0 ? "scope.key.special" : "scope.key";
        auto key_segs = std::vector<rich::Segment>{
            {k, con.get_style(key_style, "")},
            {" =", con.get_style("scope.equals", "")},
        };
        auto const& vlines = L.value_lines[i];
        const size_t n = std::max<size_t>(vlines.size(), 1);
        for (size_t j = 0; j < n; ++j) {
            std::vector<rich::Segment> row;
            auto key = (j == 0) ? right_justify(key_segs, L.key_w)
                                : std::vector<rich::Segment>{{std::string(L.key_w, ' '),
                                                              rich::detail::kNoneStyle()}};
            row.insert(row.end(), key.begin(), key.end());
            row.push_back({" ", rich::detail::kNoneStyle()});
            if (j < vlines.size()) {
                size_t vw = 0;
                for (const auto& s : vlines[j]) vw += unicode::string_cell_len(s.text);
                for (const auto& s : vlines[j])
                    if (!s.text.empty()) row.push_back(s);
                if (vw < L.val_w)
                    row.push_back({std::string(L.val_w - vw, ' '), rich::detail::kNoneStyle()});
            }
            rows.push_back(std::move(row));
        }
    }

    // Panel.fit(title, border_style="scope.border", padding=(0,1)) — the
    // C++ Panel applies the (0,1) padding itself.
    auto table = scope_detail::ScopeTable{rows};
    rich::panel::PanelOptions po;
    po.title = sc.title;
    po.border_style = "scope.border";
    po.expand = false;
    rich::panel::Panel panel(AnyRenderable(table), po);
    return panel.render(con, opt);
}
inline std::pair<size_t, size_t> measure_item(const ScopeRenderable& sc, const rich::Console& con,
                                              const rich::Options& opt) {
    // Panel.fit measurement parity: the fitted panel's rendered extent.
    auto segs = render_item(sc, con, opt);
    size_t w = 0, line_w = 0;
    for (const auto& s : segs) {
        size_t start = 0;
        for (;;) {
            const size_t nl = s.text.find('\n', start);
            const bool last = (nl == std::string::npos);
            line_w += unicode::string_cell_len(s.text.substr(start, last ? s.text.size() - start : nl - start));
            if (!last) {
                w = std::max(w, line_w);
                line_w = 0;
                start = nl + 1;
            } else break;
        }
    }
    if (line_w > 0) w = std::max(w, line_w);
    return {w, w};
}

// Python rich.scope.render_scope: sort dunder keys first (then the rest),
// each group case-insensitive alphabetical (stable — Python sorted() with
// key (not key.startswith("__"), key.lower())); values are caller-supplied
// renderables (typically rich::pretty::pretty(v)).
inline AnyRenderable render_scope(const std::vector<std::pair<std::string, AnyRenderable>>& items,
                                  std::string title = "") {
    ScopeRenderable sc;
    sc.items = items;
    sc.title = std::move(title);
    std::stable_sort(sc.items.begin(), sc.items.end(), [](const auto& a, const auto& b) {
        const bool a_sp = a.first.rfind("__", 0) == 0;
        const bool b_sp = b.first.rfind("__", 0) == 0;
        if (a_sp != b_sp) return a_sp;  // dunders first
        return scope_detail::lower(a.first) < scope_detail::lower(b.first);
    });
    return AnyRenderable(sc);
}

}  // namespace rich
