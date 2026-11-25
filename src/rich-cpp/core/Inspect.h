#pragma once
// Structured port of Python rich.inspect.Inspect (15.0.0).
//
// C++ has no dir()/getattr()/docstrings/callable inspection, so the caller
// supplies the data (title, signature, doc, value, fields); the rendering
// follows Inspect._render exactly:
//   1. signature Text — ("{prefix} ", "inspect.<prefix>") +
//      (qualname, "inspect.callable") + ReprHighlighter("(args):") — then ""
//   2. doc Text ("inspect.help" + ReprHighlighter) — then ""
//   3. value Panel(Pretty, border_style="inspect.value.border") — then ""
//   4. Table.grid(padding=(0,1), expand=False), column justify="right":
//        key = Text.assemble((name, "inspect.attr" | "inspect.attr.dunder"),
//                            (" =", "inspect.equals"))
//        error row: key stylized "inspect.error" + highlighter(repr(error))
//        callable row: skipped unless methods; else signature (+ doc styled
//        "inspect.doc") or the highlighted value
//        else the highlighted value repr
//   5. empty table + not_shown_count>0:
//      "[b cyan]N[/][i] attribute(s) not shown.[/i] Run
//       [b][magenta]inspect[/]([not b]inspect[/])[/b] for options."
//   all inside Panel.fit(Group(items), title, border_style="scope.border").
//
// Divergences (documented):
//   - value_repr / field.value are caller-supplied repr/pretty strings
//     (markup); Python builds them with Pretty(obj, indent_guides=True,
//     max_length=10, max_string=60, highlighter=ReprHighlighter).
//   - title is a caller-supplied markup string; Python uses
//     ReprHighlighter(str(obj)) or ReprHighlighter(str(type(obj))) when no
//     title is given.
//   - sort mirrors Python: ascending (is_callable, name.strip('_').lower()).

#include <rich_core.h>
#include <Text.h>
#include <Highlighter.h>
#include <panel/Panel.h>
#include <panel/Table.h>
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <vector>

namespace rich::inspect {

using panel::Panel;
using panel::PanelOptions;

// One attribute row (Python: key, (error, value) from safe_getattr).
struct Field {
    std::string name;
    std::string value;  // repr/pretty string of the value (non-callable, or
    // a callable without a signature); may contain markup
    bool is_callable{false};
    std::optional<std::string> error;      // repr of the exception raised
    std::optional<std::string> signature;  // callable: "name(args):" text
    std::optional<std::string> doc;        // callable: docstring
};

// Python rich.inspect.Inspect.
class Inspect {
public:
    // Python __init__ flags (help/private/dunder/all affect key filtering,
    // which the caller performs before filling fields).
    std::string title;                      // title markup
    std::optional<std::string> signature;   // "(args):" of the object
    std::string prefix{"def"};              // "def" | "class" | "async def"
    std::string qualname;                   // object name in the signature
    std::optional<std::string> doc;         // formatted docstring
    std::optional<std::string> value_repr;  // pretty value (value panel)
    std::vector<Field> fields;
    size_t not_shown_count{0};

    bool docs{true};
    bool methods{false};
    bool value{true};
    bool sort{true};

    std::vector<rich::Segment> render(const rich::Console& con,
                                      const rich::Options& opt) const {
        auto items = build_items();
        const Group group(std::move(items));
        PanelOptions po;
        po.title = title;
        po.border_style = "scope.border";
        const Panel panel = Panel::fit(AnyRenderable(group), po);
        return panel.render(con, opt);
    }
    std::pair<size_t, size_t> measure(const rich::Console& con,
                                      const rich::Options& opt) const {
        auto items = build_items();
        const Group group(std::move(items));
        PanelOptions po;
        po.title = title;
        po.border_style = "scope.border";
        const Panel panel = Panel::fit(AnyRenderable(group), po);
        return panel.measure(con, opt);
    }

private:
    static std::string strip_underscores(std::string s) {
        while (!s.empty() && s.front() == '_') s.erase(s.begin());
        while (!s.empty() && s.back() == '_') s.pop_back();
        for (auto& c : s)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    // Python _get_signature assembly for the object-level signature.
    std::string signature_markup() const {
        ReprHighlighter highlighter;
        std::string prefix_style = "inspect." + prefix;
        for (auto& c : prefix_style)
            if (c == ' ') c = '_';
        text::Text sig = highlighter(*signature);
        return std::string("[") + prefix_style + "][" + prefix + " [/" +
                           prefix_style + "][inspect.callable]" +
                           markup_escape(qualname) + "[/inspect.callable]" +
                           sig.markup();
    }

    // Python Text(_doc, style="inspect.help") + highlighter.
    static text::Text doc_text(const std::string& doc) {
        ReprHighlighter highlighter;
        text::Text t = text::Text::from_markup(
            std::string("[inspect.help]") + markup_escape(doc) +
            "[/inspect.help]");
        return highlighter(t);
    }

    // Python key_text = Text.assemble((key, attr style), (" =", inspect.equals)).
    static std::string key_markup(const std::string& key) {
        const char* style =
            key.size() >= 2 && key.front() == '_' && key[1] == '_'
                ? "inspect.attr.dunder"
                : "inspect.attr";
        return std::string("[") + style + "]" + markup_escape(key) +
               "[/" + style + "][inspect.equals] =[/inspect.equals]";
    }

    // Python: Pretty(value, highlighter=highlighter) -> highlighted repr text.
    static std::string value_markup(const std::string& value) {
        ReprHighlighter highlighter;
        return highlighter(value).markup();
    }

    std::vector<AnyRenderable> build_items() const {
        std::vector<AnyRenderable> items;
        auto blank = [] { return AnyRenderable(text::Text()); };

        if (signature.has_value()) {
            items.push_back(
                AnyRenderable(text::Text::from_markup(signature_markup())));
            items.push_back(blank());
        }
        if (docs && doc.has_value()) {
            items.push_back(AnyRenderable(doc_text(*doc)));
            items.push_back(blank());
        }
        if (value && value_repr.has_value()) {
            PanelOptions vo;
            vo.border_style = "inspect.value.border";
            Panel value_panel(
                AnyRenderable(text::Text::from_markup(*value_repr)), vo);
            items.push_back(AnyRenderable(value_panel));
            items.push_back(blank());
        }

        // Python items_table = Table.grid(padding=(0, 1), expand=False),
        // add_column(justify="right").
        table::TableOptions to;
        to.has_box = false;
        to.expand = false;
        to.show_header = false;
        to.show_footer = false;
        to.show_edge = false;
        to.show_lines = false;
        to.leading = 0;
        to.padding_top = 0;
        to.padding_right = 1;
        to.padding_bottom = 0;
        to.padding_left = 1;
        to.collapse_padding = true;
        to.pad_edge = false;
        table::Table t(to);
        t.add_column(table::ColumnOptions{.justify = table::Justify::Right});

        std::vector<Field> rows = fields;
        if (sort)
            std::stable_sort(rows.begin(), rows.end(),
                             [](const Field& a, const Field& b) {
                                 if (a.is_callable != b.is_callable)
                                     return !a.is_callable;  // False < True
                                 const auto ka = strip_underscores(a.name);
                                 const auto kb = strip_underscores(b.name);
                                 return ka < kb;
                             });

        size_t row_count = 0;
        for (const auto& f : rows) {
            const std::string key_text = key_markup(f.name);
            if (f.error.has_value()) {
                ReprHighlighter highlighter;
                const std::string warning =
                    "[inspect.error]" + key_text + "[/inspect.error]";
                t.add_row({warning, highlighter(*f.error).markup()});
                ++row_count;
                continue;
            }
            if (f.is_callable) {
                if (!methods) continue;
                if (f.signature.has_value()) {
                    ReprHighlighter highlighter;
                    text::Text cell = highlighter(*f.signature);
                    if (docs && f.doc.has_value()) {
                        cell.append(f.doc->find('\n') != std::string::npos
                                        ? std::string_view("\n")
                                        : std::string_view(" "));
                        text::Text d =
                            text::Text::from_markup(std::string("[inspect.doc]") +
                                                    markup_escape(*f.doc) +
                                                    "[/inspect.doc]");
                        cell.append(highlighter(d));
                    }
                    t.add_row({key_text, cell.markup()});
                    ++row_count;
                } else {
                    t.add_row({key_text, value_markup(f.value)});
                    ++row_count;
                }
            } else {
                t.add_row({key_text, value_markup(f.value)});
                ++row_count;
            }
        }

        if (row_count > 0) {
            items.push_back(AnyRenderable(t));
        } else if (not_shown_count > 0) {
            items.push_back(AnyRenderable(text::Text::from_markup(
                "[b cyan]" + std::to_string(not_shown_count) +
                "[/][i] attribute(s) not shown.[/i] Run [b][magenta]inspect"
                "[/]([not b]inspect[/])[/b] for options.")));
        }
        return items;
    }
};

inline std::vector<Segment> render_item(const Inspect& i, const Console& con,
                                        const Options& opt) {
    return i.render(con, opt);
}
inline std::pair<size_t, size_t> measure_item(const Inspect& i, const Console& con,
                                              const Options& opt) {
    return i.measure(con, opt);
}

}  // namespace rich::inspect
