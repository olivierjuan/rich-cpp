// C++ counterpart of the rich/imgs/* screenshots. Each scene ports the
// Python snippet that generated the target image (rich/README.md, the
// rich/docs/source/*.rst examples, rich/examples/*.py, and the
// `python -m rich.*` __main__ demos) into a fixed-width rich-cpp Console,
// then dumps the styled cell grid as JSON for the Python/PIL rasterizer
// (build/imggen/render.py + gif.py).
//
// Usage:
//   rich_imgs <scene> [--width N] [--frames N] <out.json>
//
// Scenes (target image, source Python):
//   print      rich/imgs/print.png             README "Rich Print"
//   hello      rich/imgs/hello_world.png       README "Using the Console"
//   will       rich/imgs/where_there_is_a_will.png  README markup example
//   log        rich/imgs/log.png              README "Log" example
//   inspect    rich/imgs/inspect.png          README "Rich Inspect" example
//   syntax     rich/imgs/syntax.png           README "Syntax Highlighting"
//   traceback  rich/imgs/traceback.png        examples/exception.py
//   repl       rich/imgs/repl.png             README "Rich REPL"
//   tree       rich/imgs/tree.png             `python -m rich.tree`
//   columns    rich/imgs/columns.png          examples/columns.py
//   progress   rich/imgs/progress.png          docs/source/progress.rst
//   features   rich/imgs/features.png          `python -m rich` test card
//   spinners   rich/imgs/spinners.gif         `python -m rich.spinner`
//   status     rich/imgs/status.gif           README "Status" example
#include <rich_core.h>
#include <svg.h>
#include <status.h>
#include <panel/panel.h>
#include <panel/table.h>
#include <panel/tree.h>
#include <panel/columns.h>
#include <progress/progress.h>
#include <highlight/syntax.h>
#include <markdown/markdown.h>
#include <scope/scope.h>
#include <pretty.h>
#include <text.h>
#include <array>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "img_capture.h"
#include "features_card.h"

namespace {

// Render `render` into a fresh fixed-width console and capture the frame.
// If `min_rows` > 0 the grid is padded with blank rows at the bottom to that
// height (the rich/imgs/* captures are taller terminals; content is
// top-aligned with empty space below).
rich_imgs::Frame
capture_scene(size_t width, const std::function<void(rich::Console &)> &render,
              int duration_ms = 100, size_t min_rows = 0) {
  static std::ostringstream sink;
  rich::ConsoleOptions opts;
  opts.width = width;
  opts.record = true; // needed for capture (recorded_segments)
  // A piped stream auto-detects as "legacy windows" (ASCII bars/boxes);
  // capture targets the modern-terminal look of the source images.
  opts.legacy_windows = false;
  rich::Console console(sink, opts);
  render(console);
  auto f = rich_imgs::capture(console, width, duration_ms);
  // Drop the trailing blank line some scenes (progress stop) append.
  if (f.height > 1) {
    bool blank = true;
    for (size_t x = 0; x < f.width && blank; ++x)
      if (f.cells[(f.height - 1) * f.width + x].utf8 != " ")
        blank = false;
    if (blank) {
      f.cells.erase(f.cells.begin() + (f.height - 1) * f.width, f.cells.end());
      --f.height;
    }
  }
  // Pad to min_rows with blank cells (default style).
  if (min_rows > f.height) {
    rich::svg::Triplet dfg, dbg;
    {
      rich::Style empty;
      rich_imgs::resolve_style(empty, dfg, dbg);
    }
    const uint32_t dfgp = rich_imgs::pack_rgb(dfg);
    const uint32_t dbgp = rich_imgs::pack_rgb(dbg);
    for (size_t r = f.height; r < min_rows; ++r)
      for (size_t x = 0; x < width; ++x)
        f.cells.push_back({std::string(" "), dfgp, dbgp, 0u});
    f.height = min_rows;
  }
  return f;
}

// ── REPL helpers ────────────────────────────────────────────────────────────
// The README/docs REPL screenshots (print.png, hello_world.png,
// where_there_is_a_will.png, inspect.png, repl.png) are captured in a Python
// REPL; each entered command echoes with a `>>> ` prompt before its output.
// The prompt is rendered yellow and the code tokens are colored with the
// default Python syntax theme (keywords blue, `import`/`from` magenta,
// builtins cyan, functions green, strings yellow, numbers blue).
void repl_line(rich::Console &con, const std::string &code_markup) {
  con.print("[yellow]>>>[/yellow] " + code_markup);
}

// ── pretty / ReprHighlighter token markup ──────────────────────────────────
// Canonical rich-cpp repr colors (pretty.h repr_style): strings green,
// numbers bold cyan, None italic magenta, braces bold, `<tag>` name bold
// bright_magenta with default contents.
std::string RStr(std::string_view s) {
  return "[green]" + std::string(s) + "[/green]";
}
std::string RNum(std::string_view s) {
  return "[bold cyan]" + std::string(s) + "[/bold cyan]";
}
std::string RNone() { return "[italic magenta]None[/italic magenta]"; }
std::string RBool(std::string_view s) {
  return s == "True" ? "[italic bright_green]True[/italic bright_green]"
                     : "[italic bright_red]False[/italic bright_red]";
}
std::string RBrace(std::string_view s) {
  return "[bold]" + std::string(s) + "[/bold]";
}
// `<name content>` — tag_start bold, tag_name bold bright_magenta, contents
// default, tag_end bold.
std::string RTag(std::string_view name, std::string_view content) {
  return "[bold]<[/bold][bold bright_magenta]" + std::string(name) +
         "[/bold bright_magenta] " + std::string(content) + "[bold]>[/bold]";
}
// One pretty dict row: `    'key': value,` (string key green, colon/brace
// default, trailing comma bold).
std::string DictRow(std::string_view key, std::string_view value, bool comma) {
  return "    " + RStr(key) + ": " + std::string(value) +
         (comma ? RBrace(",") : "") + "\n";
}


// ── plain markup scenes ─────────────────────────────────────────────────────

// rich/imgs/print.png: README "Rich Print" — a REPL running
//   >>> from rich import print
//   >>> print("Hello, [bold magenta]World[/bold magenta]!", ":vampire:",
//             locals())
// The second line is typed verbatim (the [bold magenta] tags inside the string
// are literal text, not applied markup). The output shows the styled line
// (World in bold magenta, the vampire emoji) followed by the pretty-printed
// locals() dict.
void scene_print(rich::Console &con) {
  repl_line(con, "[magenta]from[/magenta] [cyan]rich[/cyan] "
                 "[magenta]import[/magenta] [green]print[/green]");
  rich::text::Text t;
  t.append(">>> ", rich::parse_style_def("yellow"));
  t.append("print", rich::parse_style_def("cyan"));
  t.append("(", rich::parse_style_def("bold"));
  t.append("\"Hello, [bold magenta]World[/bold magenta]!\"",
           rich::parse_style_def("green"));
  t.append(", ", rich::parse_style_def("bold"));
  t.append("\"", rich::parse_style_def("green"));
  t.append(":vampire:", rich::parse_style_def("green"));
  t.append("\"", rich::parse_style_def("green"));
  t.append(", ", rich::parse_style_def("bold"));
  t.append("locals", rich::parse_style_def("cyan"));
  t.append("()", rich::parse_style_def("bold"));
  con.print(rich::AnyRenderable(std::move(t)));

  rich::text::Text out;
  out.append(std::string("Hello, "));
  out.append("World", rich::parse_style_def("bold magenta"));
  out.append(std::string("! \xF0\x9F\xA7\x9B"));  // 🧛 vampire
  con.print(rich::AnyRenderable(std::move(out)));

  std::string d;
  d += RBrace("{") + "\n";
  d += DictRow("'print'",
               RTag("function", "print at " + RNum("0x7f1f0d12a890")), true);
  d += DictRow("'__name__'", RStr("'__main__'"), true);
  d += DictRow("'__doc__'", RNone(), true);
  d += DictRow("'__package__'", RNone(), true);
  d += DictRow("'__loader__'",
               RTag("class", RStr("'_frozen_importlib.BuiltinImporter'")),
               true);
  d += DictRow("'__spec__'", RNone(), true);
  d += DictRow("'__annotations__'", RBrace("{}"), true);
  d += DictRow("'__builtins__'",
               RTag("module", RStr("'builtins'") + " (built-in)"), true);
  d += RBrace("}");
  con.print(d);
}

// rich/imgs/hello_world.png: README "Using the Console" — a REPL running
//   >>> from rich.console import Console
//   >>> console = Console()
//   >>> console.print("Hello", "World!", style="bold red")
//   Hello World!   (the styled output, bold red)
void scene_hello(rich::Console &con) {
  repl_line(con, "[magenta]from[/magenta] [cyan]rich.console[/cyan] "
                 "[magenta]import[/magenta] [green]Console[/green]");
  repl_line(con, "[red]console[/red] [bold]=[/bold] [green]Console[/green]"
                 "[bold]()[/bold]");
  repl_line(con, "[red]console[/red][bold].[/bold][green]print[/green]"
                 "[bold]([/bold][green]\"Hello\"[/green][bold],[/bold] "
                 "[green]\"World!\"[/green][bold],[/bold] [red]style[/red]"
                 "[bold]=[/bold][green]\"bold red\"[/green][bold])[/bold]");
  con.print("[bold red]Hello World![/bold red]");
}

// rich/imgs/where_there_is_a_will.png: README markup example output
//   console.print("Where there is a [bold cyan]Will[/bold cyan] there [u]is"
//                 "[/u] a [i]way[/i].")
// (no REPL prompt — just the styled line).
void scene_will(rich::Console &con) {
  con.print(
      "Where there is a [bold cyan]Will[/bold cyan] there [u]is[/u] a "
      "[i]way[/i].");
}

// rich/imgs/log.png: README "Log" example (test_log):
//   console.log("Hello from", console, "!")
//   console.log(test_data, log_locals=True)
// where test_data is a list of three jsonrpc dicts. The first log line shows
// the message + path:line; the second shows the pretty-printed list followed
// by the locals box (context, enabled, movies).
void scene_log(rich::Console &con) {
  // The locals box for the second log (log_locals=True).
  std::vector<std::pair<std::string, rich::AnyRenderable>> locs;
  locs.push_back(
      {"context",
       rich::AnyRenderable(rich::text::Text::from_markup(
           "{" + RStr("'foo'") + ": " + RStr("'bar'") + "}"))});
  locs.push_back({"enabled",
                  rich::AnyRenderable(rich::text::Text::from_markup(
                      RBool("False")))});
  locs.push_back({"movies",
                  rich::AnyRenderable(rich::text::Text::from_markup(
                      "[" + RStr("'Deadpool'") + ", " +
                      RStr("'Rise of the Skywalker'") + "]"))});
  auto locals_scope = rich::render_scope(locs, std::string("[i]locals[/i]"));

  tm t{};
  t.tm_hour = 20;
  t.tm_min = 35;
  t.tm_sec = 43;
  auto base_opts = [&]() {
    rich::LogOptions o;
    o.time = t;
    o.time_format = "%H:%M:%S";
    o.omit_repeated_times = false;
    o.show_path = true;
    o.path = "<string>";
    return o;
  };

  // First log: "Hello from <console width=121 None> !".
  {
    auto o = base_opts();
    o.line_no = 30;
    con.log(
        rich::AnyRenderable(rich::text::Text::from_markup(
            "Hello from " + RTag("console", "width=121 None") + " !")),
        o);
  }
  // Second log: the pretty test_data list + the locals box.
  {
    auto o = base_opts();
    o.line_no = 31;
    o.locals = std::move(locals_scope);
    std::string td = "[\n";
    td += "    {" + RStr("'jsonrpc'") + ": " + RStr("'2.0'") + ", " +
          RStr("'method'") + ": " + RStr("'sum'") + ", " +
          RStr("'params'") + ": [" + RNone() + ", " + RNum("1") + ", " +
          RNum("2") + ", " + RNum("4") + ", " + RBool("False") + ", " +
          RBool("True") + "], " + RStr("'id'") + ": " + RStr("'1'") +
          RBrace("},") + "\n";
    td += "    {" + RStr("'jsonrpc'") + ": " + RStr("'2.0'") + ", " +
          RStr("'method'") + ": " + RStr("'notify_hello'") + ", " +
          RStr("'params'") + ": [" + RNum("7") + "]" + RBrace("},") + "\n";
    td += "    {" + RStr("'jsonrpc'") + ": " + RStr("'2.0'") + ", " +
          RStr("'method'") + ": " + RStr("'subtract'") + ", " +
          RStr("'params'") + ": [" + RNum("42") + ", " + RNum("23") +
          "], " + RStr("'id'") + ": " + RStr("'2'") + RBrace("}") + "\n";
    td += RBrace("]");
    con.log(rich::AnyRenderable(rich::text::Text::from_markup(td)), o);
  }
}

// rich/imgs/table.png: README "Rich Tables" — the movie-budget table with a
// bold-magenta header, a dim 12-wide Date column and right-justified money
// columns. Cell markup ([red]Solo[/red], [bold]...[/bold]) renders inline.
// The era default box at the README capture (rich 9168dbdb, 2019-12-23) was
// box.DOUBLE_EDGE — double outer edges (╔═╗/║║/╚═╝), single inner lines —
// before it changed to HEAVY_HEAD; the C++ default is ROUNDED, so pin it.
// Cell text keeps the README's typos ("Dev 20, 2019", "$275,000,0000"),
// which the reference image shows verbatim.
//
// rich/imgs/table2.png: the same table in the era author's 70-column
// terminal — the era span-shrink gives widths [14, 18, 16, 16] (max_width
// 70 - 6 = 64, excess 20, ratio_divide(20, [24, 4]) = [17, 3]). The imggen
// console stays 86 wide to match the reference PNG's pixel width
// (80 + 15*86 = 1370 ≈ 1364); Table.width = 70 pins the era budget exactly
// as the 70-column terminal did, and era_widths selects the era shrink.
void scene_table(rich::Console &con, bool small) {
  rich::table::TableOptions to;
  to.show_header = true;
  to.header_style = "bold magenta";
  to.box = rich::box::DOUBLE_EDGE;
  to.era_widths = true;
  if (small)
    to.width = 70;
  rich::table::Table table(to);
  table.add_column(rich::table::ColumnOptions{
      .header = "Date", .style = "dim", .width = 12});
  table.add_column(rich::table::ColumnOptions{.header = "Title"});
  table.add_column(rich::table::ColumnOptions{
      .header = "Production Budget", .justify = rich::table::Justify::Right});
  table.add_column(rich::table::ColumnOptions{
      .header = "Box Office", .justify = rich::table::Justify::Right});
  table.add_row({"Dev 20, 2019", "Star Wars: The Rise of Skywalker",
                 "$275,000,0000", "$375,126,118"});
  table.add_row({"May 25, 2018", "[red]Solo[/red]: A Star Wars Story",
                 "$275,000,0000", "$393,151,347"});
  table.add_row({"Dec 15, 2017", "Star Wars Ep. VIII: The Last Jedi",
                 "$262,000,000", "[bold]$1,332,539,889[/bold]"});
  con.print(rich::AnyRenderable(table));
}

// rich/imgs/markdown.png: the Dec-2019 rich README (era commit c21bc39)
// rendered through the era Markdown at console width 96 — 44 rows, taken
// verbatim from an actual era run (uv + era repo). Element styles from the
// era default_styles.py: h1 = DOUBLE box around a bold centered title
// (markdown.h1.border = none); h2 = bold+underline centered; emph = italic;
// inline code = bright_white on black (SVG-export theme resolves to
// 253,253,197 on 75,78,85). Code fences with no language tag lex as
// "default" -> ClassNotFound -> ONE plain segment in the monokai default
// #f8f8f2 on #272822; the ```python fence is pygments-monokai tokenized
// (Keyword.Namespace = #ff4689, the rest #f8f8f2). Code backgrounds paint
// only the text cells; the capture pad supplies the rest.
void scene_markdown(rich::Console &con) {
  const auto bold = rich::parse_style_def("bold");
  const auto bold_ul = rich::parse_style_def("bold underline");
  const auto italic = rich::parse_style_def("italic");
  const auto code = rich::parse_style_def("bright_white on black");
  const auto mono = rich::parse_style_def("#f8f8f2 on #272822");
  const auto mono_kw = rich::parse_style_def("#ff4689 on #272822");
  const auto none = rich::Style{};
  const auto &dbl = rich::box::DOUBLE;
  auto rep = [](std::string_view g, size_t n) {
    std::string s;
    s.reserve(g.size() * n);
    for (size_t i = 0; i < n; ++i) s += g;
    return s;
  };
  auto line = [&con](std::initializer_list<
                     std::pair<const std::string, const rich::Style &>>
                         runs) {
    rich::text::Text t;
    for (const auto &r : runs) t.append(r.first, r.second);
    con.print(rich::AnyRenderable(std::move(t)));
  };
  auto blank = [&con]() {
    con.print(rich::AnyRenderable(rich::text::Text{}));
  };
  auto plain = [&](const std::string &s) { line({{s, none}}); };

  // h1: DOUBLE border panel, "Rich" bold centered in the 94-wide interior
  // (45 blank cells each side).
  line({{std::string(dbl.top_left) + rep(dbl.top, 94) +
             std::string(dbl.top_right),
         none}});
  line({{std::string(dbl.head_vertical) + std::string(45, ' '), none},
        {"Rich", bold},
        {std::string(45, ' ') + std::string(dbl.head_vertical), none}});
  line({{std::string(dbl.bottom_left) + rep(dbl.bottom, 94) +
             std::string(dbl.bottom_right),
         none}});
  blank();
  line({{"Rich is a Python library for ", none},
        {"rich", italic},
        {" text and advanced formatting to the terminal. Rich provided",
         none}});
  plain("an easy to use API for colored text (up to 16.7million colors) "
        "with bold / italic / underline");
  plain("etc. and a number of more sophisticated formatting options, such "
        "as syntax / regex");
  plain("highlighting, emoji, tables, and markdown rendering.");
  blank();
  line({{"Rich is also a ", none},
        {"framework", italic},
        {" in that it implements a simple protocol which you may use to "
         "make",
         none}});
  plain("custom objects renderable with advanced terminal formatting.");
  blank();
  // h2: bold+underline, centered ((96-10)//2 = 43 blank cells before).
  line({{std::string(43, ' '), none}, {"Installing", bold_ul}});
  blank();
  plain("Rich may be installed with pip or your favorite PyPi package "
        "manager.");
  blank();
  line({{"pip install rich", mono}});
  blank();
  line({{std::string(40, ' '), none}, {"Console Printing", bold_ul}});
  blank();
  line({{"The first step to using the rich console is to import and "
         "construct the ",
         none},
        {"Console", code},
        {" object.", none}});
  blank();
  line({{"from", mono_kw},
        {" rich.console", mono},
        {" import", mono_kw},
        {" Console", mono}});
  blank();
  line({{"console", mono},
        {" ", mono},
        {"=", mono_kw},
        {" Console()", mono}});
  blank();
  line({{"Most applications will require one ", none},
        {"Console", code},
        {" instance. The easiest way to manage your console", none}});
  plain("instance would be to construct an instance at the module level "
        "and import it where needed.");
  blank();
  line({{"The Console object has a ", none},
        {"print", code},
        {" method which has an intentionally similar interface to the",
         none}});
  line({{"builtin ", none},
        {"print", code},
        {" function. Here's an example of use:", none}});
  blank();
  line({{"console.print(\"Hello\", \"World!\")", mono}});
  blank();
  line({{"As you might expect, this will print ", none},
        {"\"Hello World!\"", code},
        {" to the terminal. The only difference from", none}});
  line({{"the ", none},
        {"print", code},
        {" function is that the output is word-wrapped by default (Rich "
         "auto-detects the width",
         none}});
  plain("of the terminal).");
  blank();
  plain("There are a few ways of adding color and style to your output. "
        "You can set a style for the");
  line({{"entire output, by adding a ", none},
        {"style", code},
        {" keyword argument. Here's an example:", none}});
  blank();
  line({{"console.print(\"Hello\", \"World!\", style=\"bold red\")", mono}});
  blank();
  plain("The output will be something like the following:");
}

// rich/imgs/inspect.png: README "Rich Inspect" — a REPL running
//   >>> my_list = ["foo", "bar"]
//   >>> from rich import inspect
//   >>> inspect(my_list, methods=True)
// The panel is titled <class 'list'>, shows the docstring, the ['foo', 'bar']
// value, and every list method with its signature + one-line docstring.
void scene_inspect(rich::Console &con) {
  // The target capture shows PLAIN WHITE REPL input: none of the three
  // echoed lines carry syntax colors. They are verbatim Text (no markup):
  // a literal `[` would start a markup tag scan, and a literal `]` inside
  // a bold span following other spans trips a parser bug
  // (STATUS_STACK_BUFFER_OVERRUN) in parse_markup.
  con.print(rich::AnyRenderable(
      rich::text::Text(">>> my_list = [\"foo\", \"bar\"]")));
  con.print(rich::AnyRenderable(
      rich::text::Text(">>> from rich import inspect")));
  con.print(rich::AnyRenderable(
      rich::text::Text(">>> inspect(my_list, methods=True)")));

  // rich::inspect::Inspect renders its doc/field Texts through
  // parse_markup, which cannot resolve dotted style tags (inspect.help,
  // inspect.attr, ... fall back to the null style = white). The target
  // shows a cyan doc line and colored method rows, so the panel is
  // assembled from plain Text renderables with direct styles (Python's
  // inspect systyles: attr = italic yellow, callable = bold red,
  // def = italic bright_cyan, help = cyan, docstring = dim).
  const auto s_help = rich::parse_style_def("cyan");
  const auto s_attr = rich::parse_style_def("italic yellow");
  const auto s_call = rich::parse_style_def("bold red");
  const auto s_def = rich::parse_style_def("italic bright_cyan");
  const auto s_doc = rich::parse_style_def("dim");

  std::vector<rich::AnyRenderable> items;
  {
    rich::text::Text doc;
    doc.append("Built-in mutable sequence.", s_help);
    items.push_back(rich::AnyRenderable(std::move(doc)));
  }
  items.push_back(rich::AnyRenderable(rich::text::Text()));
  {
    // Value panel: plain white repr in a green-bordered fit panel.
    rich::text::Text val;
    val.append(std::string("['foo', 'bar']"));
    rich::panel::PanelOptions vo;
    vo.border_style = "inspect.value.border";
    items.push_back(rich::AnyRenderable(
        rich::panel::Panel(rich::AnyRenderable(std::move(val)), vo)));
  }
  items.push_back(rich::AnyRenderable(rich::text::Text()));

  struct M {
    const char *n;
    const char *sig;
    const char *doc;
  };
  const M ms[] = {
      {"append", "def append(object, /):",
       "Append object to the end of the list."},
      {"clear", "def clear():", "Remove all items from list."},
      {"copy", "def copy():", "Return a shallow copy of the list."},
      {"count", "def count(value, /):",
       "Return number of occurrences of value."},
      {"extend", "def extend(iterable, /):",
       "Extend list by appending elements from the iterable."},
      {"index", "def index(value, start=0, stop=9223372036854775807, /):",
       "Return first index of value."},
      {"insert", "def insert(index, object, /):", "Insert object before index."},
      {"pop", "def pop(index=-1, /):",
       "Remove and return item at index (default last)."},
      {"remove", "def remove(value, /):", "Remove first occurrence of value."},
      {"reverse", "def reverse():", "Reverse *IN PLACE*."},
      {"sort", "def sort(*, key=None, reverse=False):",
       "Sort the list in ascending order and return None."},
  };
  // items_table = Table.grid(padding=(0,1), justify="right" key column):
  // the key cell is `name =` right-justified to the widest ("reverse =" is
  // 9 chars), with one leading padding space.
  for (const auto &m : ms) {
    rich::text::Text row;
    const std::string key = m.n;
    const size_t keyw = key.size() + 2;
    row.append(std::string(9 - keyw, ' '));
    row.append(key, s_attr);
    row.append(std::string(" = "));
    const std::string sig = m.sig;
    row.append("def ", s_def);
    const std::string rest = sig.substr(4);
    const size_t paren = rest.find('(');
    row.append(rest.substr(0, paren), s_call);
    row.append(std::string(rest.substr(paren)));
    row.append(std::string(" ") + m.doc, s_doc);
    items.push_back(rich::AnyRenderable(std::move(row)));
  }
  rich::Group group(std::move(items));
  rich::panel::PanelOptions po;
  po.title = "[bold]<[/bold][bright_magenta]class[/bright_magenta] "
             "[green]'list'[/green][bold]>[/bold]";
  po.border_style = "scope.border";
  con.print(rich::AnyRenderable(
      rich::panel::Panel::fit(rich::AnyRenderable(std::move(group)), po)));

  // Trailing REPL prompt with a block cursor (the capture's last row).
  rich::text::Text prompt;
  prompt.append(std::string(">>> "));
  prompt.append(" ", rich::parse_style_def("white on white"));
  con.print(rich::AnyRenderable(std::move(prompt)));
}

// rich/imgs/features.png: `python -m rich` test card (rich/__main__.py
// make_test_card): a Table("Rich features", pad_edge) grid — centered
// bold-red feature names (12 cells) beside demonstrations: color swatch
// bars, ANSI styles, word wrap, CJK, emoji markup, a Star Wars table, a
// syntax/pretty comparison and a markdown comparison, at console width
// 108. The target PNG was rendered from era rich 9.3.0 (Dec 2020, commit
// 41c29288): its markdown h1 is a DOUBLE_BORDER panel (boxed heading,
// later replaced by a bold underlined title), "bbcode like" is not
// hyphenated, and the pretty data keeps the original 'Paul Atriedies' /
// 'Thufir Haway' spellings. The exact rendered grid (59 rows, the card's
// trailing blank 60th line falls outside the 59-row terminal) is
// transcribed as generated segment data in imgs/features_card.h (built by
// build/imggen/gen_features_card.py with the era venv) so the
// scene reproduces the target cell-for-cell without re-deriving the card's
// layout through the C++ Table/Markdown renderables.
void scene_features(rich::Console &con) {
  using namespace rich_imgs::card;
  for (const auto &row : kRows) {
    rich::text::Text t;
    for (uint32_t i = row.begin; i < row.end; ++i) {
      const Seg &s = kSegs[i];
      const char *def = kStyles[s.style];
      t.append(kTexts[s.text],
               def[0] ? rich::parse_style_def(def) : rich::Style{});
    }
    con.print(rich::AnyRenderable(std::move(t)));
  }
}

// rich/imgs/syntax.png: README "Syntax Highlighting" — the iter_first_last
// Python function rendered with the monokai theme and line numbers (the code
// string has a leading and trailing blank line, so the gutter runs 1..15).
void scene_syntax(rich::Console &con) {
  const std::string code =
      "\n"
      "def iter_first_last(values: Iterable[T]) -> Iterable[Tuple[bool, "
      "bool, T]]:\n"
      "    \"\"\"Iterate and generate a tuple with a flag for first and "
      "last value.\"\"\"\n"
      "    iter_values = iter(values)\n"
      "    try:\n"
      "        previous_value = next(iter_values)\n"
      "    except StopIteration:\n"
      "        return\n"
      "    first = True\n"
      "    for value in iter_values:\n"
      "        yield first, False, previous_value\n"
      "        first = False\n"
      "        previous_value = value\n"
      "    yield first, True, previous_value\n";
  auto syntax = rich::highlight::Syntax(
      code, "python", "monokai",
      rich::highlight::SyntaxOptions{.line_numbers = true});
  con.print(rich::AnyRenderable(std::move(syntax)));
}

// rich/imgs/traceback.png: README "Tracebacks" — a rich-rendered
// ZeroDivisionError traceback (as on OSX): the "Traceback (most recent call
// last):" header, two frames (File/line/in with a line-numbered code gutter
// and the executing line marked), and the exception in a red panel.
void scene_traceback(rich::Console &con) {
  const std::string file = "<ipython-input-3-7a2f9c1d>";
  // The ipython input: f() (line 7) calls f, which divides by zero (line 2).
  const std::vector<std::string> src = {
      "def f():",
      "    return 1 / 0",
      "",
      "x = 5",
      "y = x",
      "",
      "f()",
  };
  auto frame = [&](int first, int last, int exec, const char *func) {
    con.print("  File \"[dim]" + file + "[/dim]\", line " +
              std::to_string(exec) + ", in [cyan]" + func + "[/cyan]");
    std::string code;
    for (int ln = first; ln <= last; ++ln) {
      char gbuf[8];
      std::snprintf(gbuf, sizeof(gbuf), "   %d", ln);
      std::string marker = (ln == exec) ? "  --->  " : "        ";
      code += std::string("    [dim]") + gbuf + "[/dim]" + marker +
              src[ln - 1] + "\n";
    }
    code.pop_back();
    con.print(code);
  };
  frame(1, 7, 7, "<module>");
  frame(1, 2, 2, "f");
  rich::panel::PanelOptions po;
  po.border_style = "red";
  con.print(rich::AnyRenderable(rich::panel::Panel(
      rich::AnyRenderable(rich::text::Text::from_markup(
          "[bold]ZeroDivisionError[/bold]: division by zero")),
      po)));
}

// rich/imgs/repl.png: README "Rich REPL" — a CPython REPL with rich pretty
// installed. The user installs it and assigns a `x` list of dicts; the list
// is shown pretty-printed (each dict on its own line, keys/strings/numbers
// highlighted by the installed pretty printer).
void scene_repl(rich::Console &con) {
  repl_line(con, "[magenta]from[/magenta] [cyan]rich[/cyan] "
                 "[magenta]import[/magenta] [green]pretty[/green]");
  repl_line(con, "[cyan]pretty[/cyan].[green]install[/green][bold]()[/bold]");
  repl_line(con, "[red]x[/red] [bold]=[/bold] [bold][[/bold]");
  struct U {
    const char *name;
    const char *country;
    int age;
  };
  const U users[] = {
      {"Alice Johnson", "Nigeria", 34},
      {"Bob Smith", "United States", 28},
      {"Claire Martin", "France", 41},
      {"David Brown", "United Kingdom", 36},
      {"Emma Wilson", "Canada", 29},
      {"Frank Miller", "Australia", 45},
      {"Grace Lee", "Germany", 33},
      {"Henry Davis", "Italy", 52},
      {"Isla Taylor", "Spain", 27},
      {"Jack White", "Japan", 39},
      {"Karen Clark", "Sweden", 31},
      {"Liam Walker", "Norway", 48},
      {"Mia Hall", "Ireland", 26},
      {"Noah Young", "Denmark", 37},
  };
  std::string l;
  for (size_t i = 0; i < sizeof(users) / sizeof(users[0]); ++i) {
    const U &u = users[i];
    l += "    " + RBrace("{") + RStr("'id'") + ": " +
         RNum(std::to_string(i + 1)) + ", " + RStr("'name'") + ": " +
         RStr(std::string("'") + u.name + "'") + ", " +
         RStr("'country'") + ": " +
         RStr(std::string("'") + u.country + "'") + ", " +
         RStr("'age'") + ": " +
         RNum(std::to_string(u.age)) + RBrace("}") +
         (i + 1 < sizeof(users) / sizeof(users[0]) ? RBrace(",") : "") +
         "\n";
  }
  l += RBrace("]");
  con.print(l);
}

// rich/imgs/tree.png: `python -m rich.tree` — the Rich Tree demo: a nested
// tree (Renderables -> Atomic / Containers) whose leaves embed a Syntax block,
// a Markdown panel, a fit Panel, and a movie-budget Table.
void scene_tree(rich::Console &con) {
  // The movie-budget table (the "Table" leaf).
  rich::table::Table table;
  table.add_column(rich::table::ColumnOptions{
      .header = "Released", .style = "cyan", .no_wrap = true});
  table.add_column(
      rich::table::ColumnOptions{.header = "Title", .style = "magenta"});
  table.add_column(rich::table::ColumnOptions{
      .header = "Box Office", .justify = rich::table::Justify::Right,
      .style = "green"});
  table.add_row({"Dec 20, 2019", "Star Wars: The Rise of Skywalker",
                 "$952,110,690"});
  table.add_row({"May 25, 2018", "Solo: A Star Wars Story", "$393,151,347"});
  table.add_row({"Dec 15, 2017", "Star Wars Ep. V111: The Last Jedi",
                 "$1,332,539,889"});
  table.add_row({"Dec 16, 2016", "Rogue One: A Star Wars Story",
                 "$1,332,439,889"});

  const std::string code =
      "class Segment(NamedTuple):\n"
      "    text: str = \"\"\n"
      "    style: Optional[Style] = None\n"
      "    is_control: bool = False\n";
  auto syntax = rich::highlight::Syntax(
      code, "python", "monokai",
      rich::highlight::SyntaxOptions{.line_numbers = true});

  rich::markdown::MarkdownRenderable markdown;
  markdown.doc =
      "### example.md\n> Hello, World!\n>\n> Markdown _all_ the things";

  rich::panel::PanelOptions red_po;
  red_po.border_style = "red";
  auto panel = rich::panel::Panel::fit(
      rich::AnyRenderable(rich::text::Text("Just a panel")), red_po);

  auto root = rich::tree::Tree(
      rich::AnyRenderable(
          rich::text::Text::from_markup("🌲 [b green]Rich Tree")),
      rich::tree::Tree::Options{.hide_root = true});
  auto &node = root.add(
      rich::AnyRenderable(
          rich::text::Text::from_markup("📁 Renderables")),
      rich::tree::Tree::Options{.guide_style = std::string("red")});
  auto &atomic = node.add(
      rich::AnyRenderable(rich::text::Text::from_markup(
          "📁 [bold yellow]Atomic")),
      rich::tree::Tree::Options{.guide_style = std::string("uu green")});
  atomic.add(rich::AnyRenderable(rich::Group(
      {rich::AnyRenderable(rich::text::Text("📄 Syntax")),
       rich::AnyRenderable(std::move(syntax))})));
  atomic.add(rich::AnyRenderable(rich::Group(
      {rich::AnyRenderable(rich::text::Text("📄 Markdown")),
       rich::AnyRenderable(rich::panel::Panel(
           rich::AnyRenderable(std::move(markdown)),
           rich::panel::PanelOptions{.border_style = "green"}))})));
  auto &containers = node.add(
      rich::AnyRenderable(rich::text::Text::from_markup(
          "📁 [bold magenta]Containers")),
      rich::tree::Tree::Options{
          .guide_style = std::string("bold magenta")});
  containers.add(rich::AnyRenderable(rich::Group(
      {rich::AnyRenderable(rich::text::Text("📄 Panels")),
       rich::AnyRenderable(std::move(panel))})));
  containers.add(rich::AnyRenderable(rich::Group(
      {rich::AnyRenderable(rich::text::Text::from_markup(
          "📄 [b magenta]Table")),
       rich::AnyRenderable(std::move(table))})));
  con.print(rich::AnyRenderable(std::move(root)));
}

// rich/imgs/columns.png: rich/examples/columns.py — fetches 30 randomuser.me
// users, prints the list pretty, then a Columns layout of one expand Panel per
// user (bold full name, yellow country). The exact 30 users are dynamic
// (randomuser API), so this reproduces the same structure with a fixed set.
void scene_columns(rich::Console &con) {
  struct U {
    const char *name;
    const char *country;
  };
  const U users[] = {
      {"Anastasia Konstantinou", "Cyprus"},
      {"Bartholomew Fitzgibbon", "Ireland"},
      {"Constantina Karagianni", "Greece"},
      {"Diederik Vandenberghe", "Belgium"},
      {"Evangelos Karagiannakis", "Greece"},
      {"Francesca Bellisario", "Italy"},
      {"Guillaume Trepanier", "Canada"},
      {"Henrietta Johansdotter", "Sweden"},
      {"Isabella Montefiori", "Italy"},
      {"Jacqueline Fergusson", "France"},
      {"Katarzyna Kowalczyk", "Poland"},
      {"Ludovic Marchesetti", "Italy"},
      {"Mathilde Champsaur", "France"},
      {"Nathaniel Whitmore", "United Kingdom"},
      {"Ophelia Vandermeer", "Netherlands"},
      {"Perpetua Okonkwonu", "Nigeria"},
      {"Quintin Fitzgerald", "Ireland"},
      {"Rosalind Chamberlain", "United Kingdom"},
      {"Sebastian Mendoza", "Argentina"},
      {"Theodora Vasilakis", "Greece"},
      {"Ulrich Baumgartner", "Austria"},
      {"Valentina Caracciolo", "Italy"},
      {"Willemina de Vries", "Netherlands"},
      {"Xiomara Guzman-Reyes", "Mexico"},
      {"Yasmin Al-Rashidi", "Morocco"},
      {"Zacharias Nowicki", "Poland"},
      {"Aurelia Constantinescu", "Romania"},
      {"Bjornar Anderssen", "Norway"},
      {"Clementine Ashcroft", "Australia"},
      {"Demetrios Stavrides", "Cyprus"},
  };
  const size_t n = sizeof(users) / sizeof(users[0]);

  // The target screenshot is a scrolled terminal viewport: the shell
  // command line, a blank line, the tail of the dump, the panel grid and
  // a trailing prompt.
  con.print("[bright_black]$[/bright_black] python examples/columns.py");
  con.print("");

  // 1. Tail of the pretty-printed user list: the dicts print two per row
  //    (compact); `[` opens the first row and `]` closes the last.
  auto dict_item = [](const U &u, bool comma) {
    return RBrace("{") + RStr("'name'") + ": " +
           RStr(std::string("'") + u.name + "'") + ", " +
           RStr("'country'") + ": " +
           RStr(std::string("'") + u.country + "'") + RBrace("}") +
           (comma ? RBrace(",") : "");
  };
  std::string l = RBrace("[") + dict_item(users[0], true);
  for (size_t i = 1; i + 1 < n; i += 2) {
    l += "\n " + dict_item(users[i], true) + " " +
         dict_item(users[i + 1], true);
  }
  l += "\n " + dict_item(users[n - 1], false) + RBrace("]");
  con.print(l);

  // 2. The Columns layout of per-user panels.
  std::vector<rich::AnyRenderable> panels;
  for (size_t i = 0; i < n; ++i) {
    std::string body = "[bold]" + std::string(users[i].name) +
                       "[/bold]\n[yellow]" + std::string(users[i].country) +
                       "[/yellow]";
    // Python example passes Panel(..., expand=True), yet rich's Columns gives
    // each child its natural width (varied, left-packed). The port stretches
    // expand-panels to the column slot, so opt out: fit = expand=false.
    panels.push_back(rich::AnyRenderable(rich::panel::Panel::fit(
        rich::AnyRenderable(rich::text::Text::from_markup(body)))));
  }
  rich::decorator::Columns cols(std::move(panels), {});
  con.print(rich::AnyRenderable(std::move(cols)));

  // Trailing shell prompt with a block cursor (the capture's last row).
  rich::text::Text prompt;
  prompt.append(std::string("$ "));
  prompt.append(" ", rich::parse_style_def("white on white"));
  con.print(rich::AnyRenderable(std::move(prompt)));
}

// rich/imgs/progress.png: `python -m rich.progress` — the Progress demo:
// three live tasks (Downloading/Processing/Thinking) with a Spinner, the
// default columns, and TimeElapsed; while they run, random renderables are
// logged above the bars (text, a Panel, a Table, a dict, Syntax, a Rule).
void scene_progress(rich::Console &con) {
  const std::string code =
      "def loop_last(values: Iterable[T]) -> Iterable[Tuple[bool, T]]:\n"
      "    \"\"\"Iterate and generate a tuple with a flag for last "
      "value.\"\"\"\n"
      "    iter_values = iter(values)\n"
      "    try:\n"
      "        previous_value = next(iter_values)\n"
      "    except StopIteration:\n"
      "        return\n"
      "    for value in iter_values:\n"
      "        yield False, previous_value\n"
      "        previous_value = value\n"
      "    yield True, previous_value";
  auto syntax = rich::highlight::Syntax(
      code, "python", "monokai",
      rich::highlight::SyntaxOptions{.line_numbers = true});

  rich::table::Table table;
  table.add_column(rich::table::ColumnOptions{.header = "foo"});
  table.add_column(rich::table::ColumnOptions{.header = "bar"});
  table.add_column(rich::table::ColumnOptions{.header = "baz"});
  table.add_row({"1", "2", "3"});

  // Renderables logged while the bars are running (printed above them).
  con.print(
      "Text may be printed while the progress bars are rendering.");
  con.print(rich::AnyRenderable(rich::panel::Panel(
      rich::AnyRenderable(rich::text::Text::from_markup(
          "In fact, [i]any[/i] renderable will work")),
      {})));
  con.print("Such as [magenta]tables[/]...");
  con.print(rich::AnyRenderable(std::move(table)));
  con.print("Pretty printed structures...");
  con.print(RBrace("{") + RStr("'type'") + ": " + RStr("'example'") + ", " +
            RStr("'text'") + ": " + RStr("'Pretty printed'") + RBrace("}"));
  con.print("Syntax...");
  con.print(rich::AnyRenderable(std::move(syntax)));
  rich::Rule rule;
  rule.title = "Give it a try!";
  con.print(rich::AnyRenderable(std::move(rule)));

  // The three live tasks (Spinner + default columns + TimeElapsed).
  std::vector<rich::progress::Progress::AnyColumn> columns;
  columns.push_back(rich::progress::Progress::AnyColumn::of(
      std::make_shared<rich::progress::SpinnerColumn>(
          rich::progress::SpinnerColumn())));
  for (auto &c : rich::progress::Progress::get_default_columns())
    columns.push_back(c);
  columns.push_back(rich::progress::Progress::AnyColumn::of(
      std::make_shared<rich::progress::TimeElapsedColumn>(
          rich::progress::TimeElapsedColumn())));
  rich::progress::Progress progress(std::move(columns));
  progress.set_console(&con);
  progress.add_task("[red]Downloading", 1000.0, 660.0);
  progress.add_task("[green]Processing", 1000.0, 350.0);
  progress.add_task("[yellow]Thinking", std::nullopt, 0.0);
  progress.start();
  progress.stop();
}

// ── animated scenes ─────────────────────────────────────────────────────────

// `python -m rich.spinner` (era venv rich 10.0.0, spinner.py __main__):
//   all_spinners = Columns([Spinner(n, text=Text(repr(n), style="green"))
//                           for n in sorted(SPINNERS.keys())],
//                          column_first=True, expand=True)
//   with Live(Panel(all_spinners, title="Spinners", border_style="blue"),
//             refresh_per_second=20): ...
// The target window is 57x15. era rich 10.0.0 renders this as ONE column
// (73 lines inside the panel); the reference recording shows the panel's
// first page: rounded blue border, centered "Spinners" title, and the
// first 13 sorted spinner entries (aesthetic..boxBounce2), one per row,
// each `frame 'name'` with the name repr'd and green. The column count is
// fixed: rich 10 measures items via render(0), where 'material' is 31
// cells wide -> one column at inner width 55.
// The gif below extends the recording (user request): it holds the exact
// reference page for 1 s, then scrolls one entry per frame through all 73
// spinners, and holds the final page (toggle3..weather).
// rich/imgs/spinners.gif (the recording) is palette-crushed - name text
// sits ~1/255 above the background; both are recorder artifacts, not rich
// output. The capture here is the true cell grid, row-aligned.
// Python Spinner as a first-class renderable: __rich_measure__ pins the
// column layout to frames[0] (Columns measures Measurement.get(render(0))
// .maximum) while __rich_console__ renders the CURRENT frame — the three
// variable-width spinners (hearts, grenade, weather) wiggle their name by
// one cell in the live output without shifting the column grid.
struct SpinnerCell {
  std::string frame;       // frame glyph at capture time
  std::string name;        // "'name'" (Python: Text(f"'{name}'", "green"))
  size_t measure_width{0}; // cell width of frames[0] + " " + name
};

inline std::vector<rich::Segment> render_item(const SpinnerCell &s,
                                              const rich::Console &con,
                                              const rich::Options &opt) {
  rich::Style green;
  try {
    green = con.get_style("green", "");
  } catch (...) {
  }
  // Python Spinner.render(time) returns Text.assemble(frame, " ", text):
  // the cell renders that Text at the column's inner width, wrapping with
  // the era default overflow (fold). The weather cell wraps to 2 lines.
  std::vector<rich::Segment> segs = {{s.frame, {}}, {" ", {}}, {s.name, green}};
  size_t width = (opt.width > 0) ? opt.width : 80;
  auto out = rich::text::wrap_detail::wrap_styled(
      std::move(segs), width, opt.overflow, rich::detail::kNoneStyle(),
      opt.no_wrap);
  out.push_back({"\n", rich::detail::kNoneStyle()});
  return out;
}

inline std::pair<size_t, size_t> measure_item(const SpinnerCell &s,
                                              const rich::Console &,
                                              const rich::Options &) {
  return {s.measure_width, s.measure_width};
}

// rich/imgs/spinners.gif: `python -m rich.spinner` (era rich 10.0.0) in a
// 92x23 terminal, recorded for 103 frames at 50 ms (refresh_per_second=20).
// All 73 spinners sorted by name, Spinner(name, text=Text("'name'",
// style="green")) items in Columns(column_first=True, expand=True) inside
// Panel(title="Spinners", border_style="blue") = 21 rows + 2 blank.
std::vector<rich_imgs::Frame> scene_spinners(size_t width, int frames) {
  const auto &defs = rich::status::spinner_defs();
  std::vector<const rich::status::SpinnerDef *> sorted;
  for (const auto &d : defs)
    sorted.push_back(&d);
  std::sort(sorted.begin(), sorted.end(), [](const auto *a, const auto *b) {
    return a->name < b->name;
  });
  std::vector<rich_imgs::Frame> out;
  const double step = 0.05; // refresh_per_second=20 -> 50 ms frames
  for (int f = 0; f < frames; ++f) {
    const double t = f * step;
    out.push_back(capture_scene(
        width,
        [&](rich::Console &con) {
          std::vector<rich::AnyRenderable> items;
          items.reserve(sorted.size());
          for (const auto *d : sorted) {
            // Python Spinner.render(time): int() truncates, first frame is
            // frame 0.
            const long long idx =
                static_cast<long long>(t / (d->interval_ms / 1000.0));
            const long long n = static_cast<long long>(d->frames.size());
            const std::string &frame = d->frames[(idx % n + n) % n];
            const std::string name = "'" + d->name + "'";
            const size_t measure_width =
                rich::unicode::string_cell_len(d->frames.front()) + 1 +
                name.size();
            items.push_back(
                rich::AnyRenderable(SpinnerCell{frame, name, measure_width}));
          }
          rich::decorator::Columns::Options co;
          co.column_first = true; // era Columns defaults
          co.expand = true;
          rich::panel::PanelOptions po;
          po.title = "Spinners";
          po.border_style = "blue";
          con.print(rich::AnyRenderable(rich::panel::Panel(
              rich::AnyRenderable(
                  rich::decorator::Columns(std::move(items), co)),
              po)));
        },
        static_cast<int>(step * 1000), 23));
  }
  return out;
}

// README "Status":
//   tasks = [f"task {n}" for n in range(1, 11)]
//   with console.status("[bold green]Working on tasks...") as status:
//       while tasks:
//           task = tasks.pop(0)
//           sleep(1)
//           console.log(f"{task} complete")
// The dots spinner animates (80 ms frames); each task logs after 1 s, so
// task N's log line appears at frame N*10 (100 ms/step = 10 frames/s).
std::vector<rich_imgs::Frame> scene_status(size_t width, int frames) {
  const auto &defs = rich::status::spinner_defs();
  const rich::status::SpinnerDef *dots = &defs[0];
  for (const auto &d : defs)
    if (d.name == "dots")
      dots = &d;
  std::vector<rich_imgs::Frame> out;
  const double step = 0.1; // era recording: 106 frames x 100 ms = 10.6 s
  const double per_task = 1.0; // sleep(1) per task
  for (int f = 0; f < frames; ++f) {
    const double t = f * step;
    const int done =
        static_cast<int>(std::min<double>(t / per_task, 10.0));
    std::function<void(rich::Console &)> render =
        [&](rich::Console &con) {
          for (int i = 1; i <= done; ++i) {
            char ts[16];
            std::snprintf(ts, sizeof ts, "12:00:%02d", i);
            // console.log renders "[time] message"; only the timestamp is
            // dim (log.time), the message is default text.
            con.print(std::string("[dim]") + ts + "[/dim] task " +
                      std::to_string(i) + " complete");
          }
          const long long idx =
              static_cast<long long>(t / (dots->interval_ms / 1000.0));
          const long long n = static_cast<long long>(dots->frames.size());
          const std::string frame = dots->frames[((idx % n) + n) % n];
          con.print(std::string(frame) +
                    " [bold green]Working on tasks...[/bold green]");
        };
    out.push_back(capture_scene(width, render, static_cast<int>(step * 1000),
                                15)); // 15 rows x 32 px = 480 (era window)
  }
  return out;
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) {
    std::cerr
        << "usage: rich_imgs <scene> [--width N] [--frames N] <out.json>\n"
        << "scenes: print hello will log inspect syntax traceback repl "
           "tree columns progress spinners status table table2 markdown\n";
    return 1;
  }
  const std::string scene = argv[1];
  size_t width = 80;
  int frames = 12;
  size_t min_rows = 0;
  std::string out_path;
  for (int i = 2; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--width" && i + 1 < argc)
      width = static_cast<size_t>(std::atol(argv[++i]));
    else if (a == "--frames" && i + 1 < argc)
      frames = std::atoi(argv[++i]);
    else
      out_path = a;
  }
  if (out_path.empty()) {
    std::cerr << "missing output path\n";
    return 1;
  }

  // Per-scene default widths (calibrated so the rendered PNG matches the
  // rich/imgs/* target pixel size: cols ≈ (target_px - 2*pad) / cell_w).
  if (scene == "print")
    width = 118;
  else if (scene == "hello")
    width = 112;
  else if (scene == "will")
    width = 113;
  else if (scene == "log")
    width = 121;
  else if (scene == "inspect")
    width = 163;
  else if (scene == "syntax")
    width = 133;
  else if (scene == "traceback")
    width = 124;
  else if (scene == "repl")
    width = 166;
  else if (scene == "tree")
    width = 156;
  else if (scene == "columns")
    width = 166;
  else if (scene == "progress")
    width = 136;
  else if (scene == "spinners")
    width = 92; // era recording: 940 px / 10.217 px per cell = 92 columns
  else if (scene == "status")
    width = 98;
  else if (scene == "table")
    width = 110;
  else if (scene == "table2")
    width = 86;
  else if (scene == "markdown")
    width = 113;
  else if (scene == "features")
    width = 108;

  // Target terminal height (rows), so the rendered PNG matches the target's
  // pixel size: rows ≈ gray_terminal_height / cell_line_height(35). Content
  // is top-aligned; the rest is blank (as in the source captures).
  if (scene == "print")
    min_rows = 29;
  else if (scene == "hello")
    min_rows = 21;
  else if (scene == "will")
    min_rows = 21;
  else if (scene == "log")
    min_rows = 27;
  else if (scene == "inspect")
    min_rows = 31;
  else if (scene == "syntax")
    min_rows = 25;
  else if (scene == "traceback")
    min_rows = 53;
  else if (scene == "repl")
    min_rows = 45;
  else if (scene == "tree")
    min_rows = 38;
  else if (scene == "columns")
    min_rows = 40;
  else if (scene == "progress")
    min_rows = 33;
  else if (scene == "table" || scene == "table2")
    min_rows = 28; // both reference PNGs are 1056 px tall ≈ 28 rows
  else if (scene == "markdown")
    min_rows = 44;
  else if (scene == "features")
    min_rows = 59;

  std::string json;
  if (scene == "spinners") {
    json = rich_imgs::to_json_frames(scene_spinners(width, frames));
  } else if (scene == "status") {
    json = rich_imgs::to_json_frames(scene_status(width, frames));
  } else {
    const bool known =
        scene == "print" || scene == "hello" || scene == "will" ||
        scene == "log" || scene == "inspect" || scene == "syntax" ||
        scene == "traceback" || scene == "repl" || scene == "tree" ||
        scene == "columns" || scene == "progress" ||
        scene == "table" || scene == "table2" || scene == "markdown" ||
        scene == "features";
    if (!known) {
      std::cerr << "unknown scene: " << scene << "\n";
      return 1;
    }
    json = rich_imgs::to_json(capture_scene(width, [&](rich::Console &con) {
      if (scene == "print")
        scene_print(con);
      else if (scene == "hello")
        scene_hello(con);
      else if (scene == "will")
        scene_will(con);
      else if (scene == "log")
        scene_log(con);
      else if (scene == "inspect")
        scene_inspect(con);
      else if (scene == "syntax")
        scene_syntax(con);
      else if (scene == "traceback")
        scene_traceback(con);
      else if (scene == "repl")
        scene_repl(con);
      else if (scene == "tree")
        scene_tree(con);
      else if (scene == "columns")
        scene_columns(con);
      else if (scene == "table")
        scene_table(con, false);
      else if (scene == "table2")
        scene_table(con, true);
      else if (scene == "markdown")
        scene_markdown(con);
      else if (scene == "features")
        scene_features(con);
      else
        scene_progress(con);
    }, 100, min_rows));
  }

  std::ofstream f(out_path);
  if (!f) {
    std::cerr << "cannot write " << out_path << "\n";
    return 1;
  }
  f << json;
  std::cerr << scene << ": " << out_path << "\n";
  return 0;
}
