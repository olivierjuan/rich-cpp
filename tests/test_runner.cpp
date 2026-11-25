#include <rich_core.h>
#include <Palette.h>
#include <FileProxy.h>
#include <box.h>
#include <Text.h>
#include <Highlighter.h>
#include <panel/Panel.h>
#include <panel/Padding.h>
#include <panel/Table.h>
#include <panel/Columns.h>
#include <panel/Tree.h>
#include <panel/Align.h>
#include <panel/Constrain.h>
#include <panel/Layout.h>
#include <scope/Scope.h>
#include <Emoji.h>
#include <Status.h>
#include <Live.h>
#include <ProgressTracker.h>
#include <Prompt.h>
#include <Track.h>
#include <Pretty.h>
#include <Logging.h>
#include <inspect/Inspect.h>
#include <ThemeStack.h>
#include <json/Json.h>
#include <ProgressBar.h>
#include <progress/Progress.h>
#include <Bar.h>
#include <Filesize.h>
#include <highlight/Syntax.h>
#include <markdown/Markdown.h>
#include <RichPrint.h>
#include <Svg.h>
#include <cassert>
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <map>
#ifdef _WIN32
#  include <io.h>
#  include <fcntl.h>
#endif

namespace {
// setenv/unsetenv are POSIX; MSVC's C++ headers declare neither (use
// _putenv_s on Windows; setenv/unsetenv elsewhere).
#ifdef _WIN32
inline void set_env(const char* k, const char* v) { _putenv_s(k, v); }
// _putenv_s(k, nullptr) fastfails in MSVC CRT 14.52; an empty value is
// ignored by every consumer here (env_size / str.isdigit), so "unset"
// means set-to-empty. The process exits at the end of the oracle case.
inline void unset_env(const char* k) { _putenv_s(k, ""); }
#else
inline void set_env(const char* k, const char* v) { setenv(k, v, 1); }
inline void unset_env(const char* k) { unsetenv(k); }
#endif
} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    if (argc < 2) {
        std::cerr << "Usage: test_runner <test_name>\n";
        return 1;
    }
    std::string test_name = argv[1];

    rich::ConsoleOptions opts{.width = 60, .record = true, .legacy_windows = false};
    std::ostringstream oss;
    rich::Console console(oss, opts);

    if (test_name == "panel_basic") {
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World", {}}),
                               {.title = "Test", .width = 20})
        ));
    } else if (test_name == "panel_multiline") {
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World\nLine 2", {}}),
                               {.title = "Title", .width = 24})
        ));
    } else if (test_name == "table_basic") {
        rich::table::Table t;
        t.add_column("Name", rich::table::Justify::Left)
         .add_column("Age", rich::table::Justify::Right);
        t.add_row({"Alice", "30"})
         .add_row({"Bob", "25"});
        console.print(rich::AnyRenderable(t));
    } else if (test_name == "rule_basic") {
        console.rule("My Rule");
    } else if (test_name == "columns_basic") {
        std::vector<rich::AnyRenderable> items;
        items.push_back(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Card 1", {}}), {.title = "A", .width = 16})
        ));
        items.push_back(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Card 2", {}}), {.title = "B", .width = 16})
        ));
        console.print(rich::decorator::columns(std::move(items), /*spacing=*/2, /*max_columns=*/2));
    } else if (test_name == "box_double") {
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Double Border", {}}),
                               {.title = "Box", .width = 20, .box = rich::box::DOUBLE})
        ));
    } else if (test_name == "box_heavy") {
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Heavy Border", {}}),
                               {.title = "Box", .width = 20, .box = rich::box::HEAVY})
        ));
    } else if (test_name == "box_ascii") {
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"ASCII Border", {}}),
                               {.title = "Box", .width = 20, .box = rich::box::ASCII})
        ));
    } else if (test_name == "text_wrap") {
        rich::ConsoleOptions small_opts{.width = 20, .record = true, .legacy_windows = false};
        std::ostringstream small_oss;
        rich::Console small_console(small_oss, small_opts);
        small_console.print(rich::AnyRenderable(
            rich::text::Text("The quick brown fox jumps over the lazy dog near the riverbank")
        ));
        std::cout << small_console.export_text();
        return 0;
    } else if (test_name == "text_wrap_cjk") {
        rich::ConsoleOptions small_opts{.width = 20, .record = true, .legacy_windows = false};
        std::ostringstream small_oss;
        rich::Console small_console(small_oss, small_opts);
        std::string hanzi = "\xE6\xBC\xA2\xE5\xAD\x97"; // 漢字
        std::string content;
        for (int k = 0; k < 10; ++k) content += hanzi;
        content += " abc def";
        small_console.print(rich::AnyRenderable(rich::text::Text(content)));
        std::cout << small_console.export_text();
        return 0;
    } else if (test_name == "text_wrap_emoji") {
        rich::ConsoleOptions small_opts{.width = 20, .record = true, .legacy_windows = false};
        std::ostringstream small_oss;
        rich::Console small_console(small_oss, small_opts);
        std::string smiley = "\xF0\x9F\x98\x80"; // 😀
        std::string flag = "\xF0\x9F\x87\xAB\xF0\x9F\x87\xB7"; // 🇫🇷
        std::string content = "a ";
        for (int k = 0; k < 15; ++k) content += smiley;
        content += " b ";
        for (int k = 0; k < 4; ++k) content += flag;
        small_console.print(rich::AnyRenderable(rich::text::Text(content)));
        std::cout << small_console.export_text();
        return 0;
    } else if (test_name == "tree_basic") {
        rich::tree::Tree t("Root");
        t.add("Child 1");
        auto& c2 = t.add("Child 2");
        c2.add("Grandchild 2.1");
        t.add("Child 3");
        console.print(rich::AnyRenderable(t));
    } else if (test_name == "align_center") {
        console.print(
            rich::AnyRenderable(rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World", {}}),
                                                   {.width = 30}))
                | rich::align::align(rich::align::Justify::Center)
        );
    } else if (test_name == "align_right") {
        console.print(
            rich::AnyRenderable(rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World", {}}),
                                                   {.width = 30}))
                | rich::align::align(rich::align::Justify::Right)
        );
    } else if (test_name == "align_left") {
        console.print(
            rich::AnyRenderable(rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World", {}}),
                                                   {.width = 30}))
                | rich::align::align(rich::align::Justify::Left)
        );
    } else if (test_name == "constrain_basic") {
        console.print(
            rich::AnyRenderable(rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World", {}}),
                                                   {.width = 30}))
                | rich::constrain::constrain(30)
        );
    } else if (test_name == "layout_row") {
        rich::ConsoleOptions l_opts{.width = 40, .height = 8, .record = true, .legacy_windows = false};
        std::ostringstream l_oss;
        rich::Console l_console(l_oss, l_opts);
        rich::layout::Layout root;
        std::vector<rich::layout::Layout> lr_children;
        lr_children.push_back(rich::layout::Layout(rich::layout::LayoutOptions{.name = "left", .size = 20}));
        lr_children.push_back(rich::layout::Layout(rich::layout::LayoutOptions{.name = "right"}));
        root.split_row(std::move(lr_children));
        root.get("left").update(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Left", {}}),
                               {.width = 18, .height = 8})));
        root.get("right").update(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Right", {}}),
                               {.width = 18, .height = 8})));
        l_console.print(rich::AnyRenderable(root));
        std::cout << l_console.export_text();
        return 0;
    } else if (test_name == "layout_column") {
        rich::ConsoleOptions l_opts{.width = 40, .height = 10, .record = true, .legacy_windows = false};
        std::ostringstream l_oss;
        rich::Console l_console(l_oss, l_opts);
        rich::layout::Layout root;
        std::vector<rich::layout::Layout> lc_children;
        lc_children.push_back(rich::layout::Layout(rich::layout::LayoutOptions{.name = "top"}));
        lc_children.push_back(rich::layout::Layout(rich::layout::LayoutOptions{.name = "bottom", .ratio = 2}));
        root.split_column(std::move(lc_children));
        root.get("top").update(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Top", {}}),
                               {.width = 38, .height = 3})));
        root.get("bottom").update(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Bottom", {}}),
                               {.width = 38, .height = 7})));
        l_console.print(rich::AnyRenderable(root));
        std::cout << l_console.export_text();
        return 0;
    } else if (test_name == "status_static") {
        // Deterministic frame 0 of the "dots" spinner with markup description.
        console.print(rich::AnyRenderable(rich::status::Status("[bold]Loading[/] data")));
    } else if (test_name == "live_static") {
        // Live's first frame is a plain render of its renderable (no padding to
        // console width), so we render the panel directly — byte-identical to
        // what rich.live.Live would draw on its first tick.
        console.print(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"Hello World\nLine 2", {}}),
                               {.title = "Live", .width = 24})
        ));
    } else if (test_name == "progress_tracker") {
        // Deterministic: fixed injected clock (start at t=0, render at t=0) so
        // elapsed is zero and speed/ETA are unknown ("-:--:--"), matching the
        // Python oracle generated with get_time=lambda: 100.0.
        rich::progress::ProgressTracker tracker;
        auto t0 = std::chrono::nanoseconds{0};
        int r1 = tracker.add_task({.description = "Downloading", .total = 100}, t0);
        int r2 = tracker.add_task({.description = "Processing", .total = 200}, t0);
        tracker.update(r1, 42, 100, t0);
        tracker.update(r2, 137, 200, t0);
        auto segs = tracker.render(console, rich::Options{.width = 60}, t0);
        for (const auto& s : segs) std::cout << s.text;
        return 0;
    } else if (test_name == "progress_speed") {
        // Rolling-window speed/ETA: task starts at t=100s; the clock advances
        // 5s before each update so sample timestamps differ (mirroring the
        // Python oracle's mutable get_time closure).
        //   samples [(105, 42), (110, 42)] -> speed 8.4 it/s, remaining 16
        //   -> ceil(16 / 8.4) = 2 -> ETA "0:00:02". The second task has one
        //   sample, so its ETA stays "-:--:--".
        using namespace std::chrono;
        const auto sec = [](double s) { return nanoseconds{static_cast<long long>(s * 1e9)}; };
        rich::progress::ProgressTracker tracker;
        int r1 = tracker.add_task({.description = "Downloading", .total = 100}, sec(100));
        int r2 = tracker.add_task({.description = "Processing", .total = 200}, sec(100));
        tracker.update(r1, 42, 100, sec(105));
        tracker.update(r2, 137, 200, sec(105));
        tracker.update(r1, 84, 100, sec(110));
        auto segs = tracker.render(console, rich::Options{.width = 60}, sec(110));
        for (const auto& s : segs) std::cout << s.text;
        return 0;
    } else if (test_name == "export_svg") {
        // SVG terminal snapshot: styled markup + strike + link + plain,
        // mirroring the Python oracle (record=True, width=80).
        // Covers: default theme, clear=True (second export renders an empty
        // terminal), MONOKAI theme, line-through CSS.
        rich::ConsoleOptions svg_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console svg_console(oss, svg_opts);
        svg_console.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]");
        svg_console.print("[strike]gone[/strike] [link=https://a.b]site[/link]");
        svg_console.print("plain");
        std::cout << svg_console.export_svg("Rich");
        std::cout << "\n===\n" << svg_console.export_svg("Rich");
        rich::Console svg_mono(oss, svg_opts);
        svg_mono.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]");
        svg_mono.print("[strike]gone[/strike] [link=https://a.b]site[/link]");
        svg_mono.print("plain");
        std::cout << "\n===\n"
                  << svg_mono.export_svg("Rich", "mono",
                                         &rich::terminal_theme::kMonokai());
        return 0;
    } else if (test_name == "export_html") {
        // HTML snapshot of the same content as the export_svg case
        // (default options, class-based styles), plus clear=True and
        // DIMMED_MONOKAI theme (class + inline modes).
        rich::ConsoleOptions h_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console hc(oss, h_opts);
        hc.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]");
        hc.print("[strike]gone[/strike] [link=https://a.b]site[/link]");
        hc.print("plain");
        std::cout << hc.export_html();
        std::cout << "\n===\n" << hc.export_html();
        rich::Console hm(oss, h_opts);
        hm.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]");
        hm.print("[strike]gone[/strike] [link=https://a.b]site[/link]");
        hm.print("plain");
        std::cout << "\n===\n"
                  << hm.export_html(false, &rich::terminal_theme::kDimmedMonokai());
        rich::Console hi(oss, h_opts);
        hi.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]");
        hi.print("[strike]gone[/strike] [link=https://a.b]site[/link]");
        hi.print("plain");
        std::cout << "\n===\n"
                  << hi.export_html(true, &rich::terminal_theme::kDimmedMonokai());
        return 0;
    } else if (test_name == "emoji_basic") {
        rich::ConsoleOptions e_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console ec(oss, e_opts);
        ec.print("Hello :smile: and :dog: and :notanemoji:");
        ec.print("[bold red]:heart:[/] variant :copyright-emoji: :copyright-text:");
        std::cout << ec.export_text();
        return 0;
    } else if (test_name == "pretty_list") {
        rich::ConsoleOptions p_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console pc(oss, p_opts);
        pc.print(rich::pretty::pretty(std::vector<int>{1, 2, 3}));
        pc.print(rich::pretty::pretty(std::vector<std::string>{"apple", "banana"}));
        pc.print(rich::pretty::pretty(std::vector<int>{}));
        std::vector<int> longv;
        for (int i = 15; i < 40; ++i) longv.push_back(i);
        pc.print(rich::pretty::pretty(longv));
        std::cout << pc.export_text();
        return 0;
    } else if (test_name == "pretty_dict") {
        rich::ConsoleOptions p_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console pc(oss, p_opts);
        pc.print(rich::pretty::pretty(std::map<std::string, int>{{"a", 1}, {"b", 2}}));
        pc.print(rich::pretty::pretty(std::map<std::string, int>{}));
        std::map<std::string, int> longd;
        for (int i = 0; i < 12; ++i) longd["key" + std::to_string(i / 10) + std::to_string(i % 10)] = i;
        pc.print(rich::pretty::pretty(longd));
        pc.print(rich::pretty::pretty(std::map<std::string, std::vector<int>>{
            {"nums", {1, 2}}, {"other", {3, 4}}}));
        std::vector<int> longv;
        for (int i = 15; i < 40; ++i) longv.push_back(i);
        pc.print(rich::pretty::pretty(std::map<std::string, std::vector<int>>{
            {"nums", longv}, {"other", {1}}}));
        std::cout << pc.export_text();
        return 0;
    } else if (test_name == "pretty_scalars") {
        rich::ConsoleOptions p_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console pc(oss, p_opts);
        pc.print(rich::pretty::pretty(42));
        pc.print(rich::pretty::pretty(1.5));
        pc.print(rich::pretty::pretty(true));
        pc.print(rich::pretty::pretty(nullptr));
        pc.print(rich::pretty::pretty(std::make_tuple(1, "two")));
        pc.print(rich::pretty::pretty(std::tuple<int>(42)));
        pc.print(rich::pretty::pretty(std::vector<std::optional<int>>{
            std::nullopt, 1, std::nullopt}));
        std::cout << pc.export_text();
        return 0;
    } else if (test_name == "pretty_options") {
        rich::ConsoleOptions p2_opts{.width = 40, .record = true, .legacy_windows = false};
        rich::Console pc2(oss, p2_opts);
        {
            rich::pretty::PrettyOptions o;
            o.max_length = 2;
            pc2.print(rich::pretty::pretty(std::vector<int>{1, 2, 3, 4, 5}, o));
        }
        {
            rich::pretty::PrettyOptions o;
            o.max_string = 5;
            pc2.print(rich::pretty::pretty(std::vector<std::string>{std::string(30, 'a'), "b"}, o));
        }
        {
            rich::pretty::PrettyOptions o;
            o.max_depth = 1;
            pc2.print(rich::pretty::pretty(std::vector<std::vector<std::vector<int>>>{
                                                {{1}, {2}}, {{3}}},
                                            o));
        }
        {
            rich::pretty::PrettyOptions o;
            o.expand_all = true;
            pc2.print(rich::pretty::pretty(std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8}, o));
        }
        {
            rich::pretty::PrettyOptions o;
            o.indent_guides = true;
            pc2.print(rich::pretty::pretty(std::vector<std::vector<std::string>>{
                                                {std::string(20, 'x')},
                                                {std::string(16, 'y')}},
                                            o));
        }
        std::cout << pc2.export_text();
        return 0;
    } else if (test_name == "json_basic") {
        rich::ConsoleOptions j_opts{.width = 80, .record = true, .legacy_windows = false};
        rich::Console jc(oss, j_opts);
        jc.print(rich::json_view::json("{\"a\": 1, \"b\": [true, null, \"x\"], \"c\": 2.5}"));
        jc.print(rich::json_view::json("[1, 2, 3]"));
        jc.print(rich::json_view::json("{}"));
        jc.print(rich::json_view::json("{\"dup\": 1, \"dup\": 2, \"s\": \"hi\\n\\u0041\", "
                                       "\"f\": -0.5, \"e\": 1e2, \"wide\": \"" +
                                       std::string(90, 'y') + "\"}"));
        jc.print(rich::json_view::json("{\"u\": \"\\u6f22\\u5b57\", \"n\": NaN, \"inf\": Infinity}"));
        std::cout << jc.export_text();
        return 0;
    } else if (test_name == "syntax_basic") {
        rich::ConsoleOptions s_opts{.width = 40, .record = true, .legacy_windows = false};
        rich::Console sc(oss, s_opts);
        const std::string py_code = "def fib(n):\n"
                                    "    \"\"\"Return the nth Fibonacci number.\"\"\"\n"
                                    "    if n <= 1:\n"
                                    "        return n\n"
                                    "    a, b = 0, 1\n"
                                    "    for _ in range(n - 1):\n"
                                    "        a, b = b, a + b\n"
                                    "    return a + b\n";
        sc.print(rich::highlight::syntax(py_code, "python"));
        const std::string cpp_code = "int main() {\n"
                                     "    // entry point\n"
                                     "    int total = 0;\n"
                                     "    for (int i = 1; i <= 10; ++i) {\n"
                                     "        total += i;\n"
                                     "    }\n"
                                     "    return total;\n"
                                     "}\n";
        rich::highlight::SyntaxOptions so;
        so.line_numbers = true;
        so.start_line = 10;
        so.highlight_lines = {12};
        sc.print(rich::highlight::syntax(cpp_code, "cpp", so));
        sc.print(rich::highlight::syntax("plain text\nwith punctuation, and words like 42\n",
                                         "text"));
        rich::highlight::SyntaxOptions so2;
        so2.line_numbers = true;
        so2.word_wrap = true;
        sc.print(rich::highlight::syntax(py_code, "python", so2));
        std::cout << sc.export_text();
        return 0;
    } else if (test_name == "markdown_basic") {
        rich::ConsoleOptions m_opts{.width = 60, .record = true, .legacy_windows = false};
        rich::Console mc(oss, m_opts);
        const std::string doc = "# Heading One\n"
                                "\n"
                                "Paragraph with **bold**, *italic*, `code`, ~~strike~~ and a\n"
                                "[link](https://example.com) plus words that wrap across lines\n"
                                "at the console width boundary.\n"
                                "\n"
                                "## Heading Two\n"
                                "\n"
                                "- alpha one\n"
                                "- beta two\n"
                                "  - nested one\n"
                                "- gamma three\n"
                                "\n"
                                "3. first item\n"
                                "3. second item\n"
                                "\n"
                                "> quoted line one\n"
                                "> quoted line two\n"
                                "\n"
                                "```python\n"
                                "def f(x):\n"
                                "    return x * 2\n"
                                "```\n";
        mc.print(rich::markdown::markdown(doc, false));
        std::cout << mc.export_text();
        return 0;
    } else if (test_name == "markdown_extras") {
        rich::ConsoleOptions m_opts{.width = 60, .record = true, .legacy_windows = false};
        rich::Console mc(oss, m_opts);
        const std::string doc = "Alpha\n"
                                "===\n"
                                "\n"
                                "Beta\n"
                                "---\n"
                                "\n"
                                "See [docs][x] and [y][] then [z]\n"
                                "\n"
                                "[x]: https://ex.com/a \"T\"\n"
                                "[y]: https://ex.com/b\n"
                                "[z]: https://ex.com/c\n"
                                "\n"
                                "After\n"
                                "\n"
                                "- [ ] open\n"
                                "- [x] done\n"
                                "* [X] caps\n"
                                "\n"
                                "Text[^1] more.\n"
                                "\n"
                                "[^1]: The definition.\n"
                                "\n"
                                "| A | B | C |\n"
                                "|:--|--:|:-:|\n"
                                "| 1 | 2 | 3 |\n"
                                "\n"
                                "A\n"
                                "=== x\n"
                                "\n"
                                "A\n"
                                "-\n"
                                "B\n"
                                "\n"
                                "Fwd [fwd] end\n"
                                "\n"
                                "[fwd]: https://f.io\n"
                                "\n"
                                "Edges [e1]( b ) [e2](<a b>) [e3](b [c]) [e4]()\n"
                                "\n"
                                "1. one\n"
                                "2) two\n"
                                "\n"
                                "- loose\n"
                                "\n"
                                "  cont\n"
                                "\n"
                                "A | B\n"
                                "-- | --\n"
                                "1 | 2\n"
                                "\n"
                                "| a\\|b | c |\n"
                                "|---|---|\n"
                                "| 1 | 2 |\n"
                                "\n"
                                "![alt text](https://example.com/img/logo.png)\n"
                                "\n"
                                "![](https://example.com/deep/path/image.png)\n";
        mc.print(rich::markdown::markdown(doc, false));
        std::cout << mc.export_text();
        return 0;
    } else if (test_name == "progress_bar_basic") {
        rich::ConsoleOptions p_opts{.width = 60, .record = true, .legacy_windows = false};
        rich::Console pc(oss, p_opts);
        for (int done : {0, 25, 50, 75, 100}) {
            rich::progress::ProgressBar bar(100, 30);
            bar.update(static_cast<size_t>(done));
            pc.print(rich::AnyRenderable(bar));
        }
        std::cout << pc.export_text();
        return 0;
    } else if (test_name == "markup_basic") {
        console.print(std::string(
            "[b]B[/b] [i]I[/i] [u red]U[/] [on yellow]Y[/] "
            "[b]n[bold]ested[/][/b] [[bracket]]"));
        std::cout << console.export_text();
        return 0;
    } else if (test_name == "padding_basic") {
        rich::ConsoleOptions p_opts{.width = 40, .record = true, .legacy_windows = false};
        std::ostringstream p_oss;
        rich::Console pc(p_oss, p_opts);
        // pad() factory ...
        pc.print(rich::decorator::pad(2)(
            rich::AnyRenderable(rich::text::Text("line one here\nline two here"))));
        // ... and pipe syntax
        pc.print(rich::AnyRenderable(rich::text::Text("pipe line\nsecond line")) |
                 rich::decorator::pad(1));
        std::cout << pc.export_text();
        return 0;
    } else if (test_name == "track_basic") {
        // track() ticks one step per element; a fully iterated range leaves
        // the task finished, so the frozen-clock render is byte-stable.
        rich::progress::ProgressTracker tracker;
        const std::chrono::nanoseconds t0{0};
        std::vector<int> items(8);
        for (auto& x : rich::progress::track(tracker, "Processing")(items)) x = 1;
        auto segs = tracker.render(console, rich::Options{.width = 60}, t0);
        for (const auto& s : segs) std::cout << s.text;
        return 0;
    } else if (test_name == "style_sgr") {
        // Raw SGR stream: forced terminal, truecolor, no_color explicitly off
        // (host shells set NO_COLOR / TERM=dumb). Compare sink bytes, one
        // print per line — bypass export_text().
        rich::ConsoleOptions s_opts{.width = 60, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        std::ostringstream s_oss;
        rich::Console sc(s_oss, s_opts);
        sc.print(std::string_view("[red]a[/][bright_red]b[/]"));
        sc.print(std::string_view("[color(196)]a[/][on color(27)]b[/]"));
        sc.print(std::string_view("[#ff8800]a[/][on #00ff88]b[/]"));
        sc.print(std::string_view("[rgb(200,100,50)]a[/][on rgb(10,20,30)]b[/]"));
        sc.print(std::string_view("[bold strike reverse]a[/]"));
        sc.print(std::string_view(
            "[blink blink2 conceal underline2 frame encircle overline]a[/]"));
        sc.print(std::string_view("[default]a[/][on default]b[/]"));
        sc.print(std::string_view("[b]alias[/bold]"));
        std::cout << s_oss.str();
        return 0;
    } else if (test_name == "style_sgr_256") {
        rich::ConsoleOptions s_opts{.width = 60, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::EightBit,
                                    .no_color = false};
        std::ostringstream s_oss;
        rich::Console sc(s_oss, s_opts);
        sc.print(std::string_view("[rgb(200,100,50)]a[/]"));
        sc.print(std::string_view("[color(196)]b[/]"));
        sc.print(std::string_view("[red]c[/]"));
        sc.print(std::string_view("[on rgb(200,100,50)]d[/]"));
        sc.print(std::string_view("[rgb(100,100,100)]e[/]"));
        std::cout << s_oss.str();
        return 0;
    } else if (test_name == "log_basic") {
        // Python resolves the caller path/line from its stack; C++ takes
        // them explicitly — the values mirror oracle_gen.py's log() lines.
        rich::ConsoleOptions l_opts{.width = 60, .record = true, .legacy_windows = false};
        std::ostringstream l_oss;
        rich::Console lc(l_oss, l_opts);
        std::tm t{};
        t.tm_year = 2026 - 1900; t.tm_mon = 6; t.tm_mday = 22;
        t.tm_hour = 21; t.tm_min = 53; t.tm_sec = 33;
        auto lo = [t](int line) {
            rich::LogOptions o;
            o.time = t;
            o.show_path = true;
            o.path = "oracle_gen.py";
            o.line_no = line;
            return o;
        };
        lc.log({std::string_view("hello world"), std::string_view("42")}, lo(432));
        lc.log({std::string_view("hello world"), std::string_view("42")}, lo(433));
        lc.log({std::string_view("[red]styled[/] message")}, lo(434));
        const std::string fifty(50, 'a');
        lc.log({std::string_view(fifty)}, lo(435));
        lc.log({}, lo(436));
        std::cout << lc.export_text();
        return 0;
    } else if (test_name == "log_sgr") {
        rich::ConsoleOptions l_opts{.width = 60, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        std::ostringstream l_oss;
        rich::Console lc(l_oss, l_opts);
        std::tm t{};
        t.tm_year = 2026 - 1900; t.tm_mon = 6; t.tm_mday = 22;
        t.tm_hour = 21; t.tm_min = 53; t.tm_sec = 33;
        auto lo = [t] {
            rich::LogOptions o;
            o.time = t;
            return o;
        };
        lc.log({std::string_view("[red]hello[/] world")}, lo());
        lc.log({std::string_view("again")}, lo());
        std::cout << l_oss.str();
        return 0;
    } else if (test_name == "logging_basic") {
        // rich::logging::RichHandler mirror of oracle_gen.py's
        // logging_basic: fixed record.created floats -> localtime_s gives
        // the same local time Python's fromtimestamp uses; explicit
        // time_format keeps strftime locale-independent.
        rich::ConsoleOptions l_opts{.width = 60, .record = true,
                                    .legacy_windows = false};
        std::ostringstream l_oss;
        rich::Console lc(l_oss, l_opts);
        rich::logging::RichHandlerOptions ho;
        ho.show_time = true;
        ho.omit_repeated_times = false;
        ho.show_level = true;
        ho.show_path = true;
        ho.markup = true;
        ho.time_format = "[%H:%M:%S]";
        rich::logging::RichHandler handler(lc, ho);
        auto emit = [&](std::string_view levelname, std::string_view msg,
                        double created, std::string_view path,
                        int lineno) {
            rich::logging::LogRecord rec;
            rec.name = "test";
            rec.levelname = std::string(levelname);
            rec.msg = std::string(msg);
            rec.created = created;
            rec.pathname = std::string(path);
            rec.lineno = lineno;
            handler.emit(rec);
        };
        emit("INFO", "GET /api/users 200", 1784750013.0, "app.py", 10);
        emit("DEBUG", "[bold]debug message[/bold]", 1784750014.0,
             "src/main.py", 42);
        emit("WARNING", "plain warning", 1784750015.0, "src/main.py", 43);
        std::cout << lc.export_text();
        return 0;
    } else if (test_name == "inspect_basic") {
        // rich::inspect::Inspect mirror of oracle_gen.py's inspect_basic:
        // caller-supplied fields (C++ has no dir()/docstrings); doc +
        // value panel + sorted rows (non-callables first: the error field
        // sorts as non-callable, matching Python's value=None sort key)
        // + callable row with signature + doc.
        rich::ConsoleOptions i_opts{.width = 60, .record = true,
                                    .legacy_windows = false};
        std::ostringstream i_oss;
        rich::Console ic(i_oss, i_opts);
        rich::inspect::Inspect ins;
        ins.title = "[b]Widget[/b]";
        ins.signature = std::nullopt;  // instance is not callable
        ins.doc = "A sample widget.";
        ins.value_repr = "Widget()";
        rich::inspect::Field boom;
        boom.name = "boom";
        boom.error = "ValueError('nope')";
        rich::inspect::Field count;
        count.name = "count";
        count.value = "3";
        rich::inspect::Field label;
        label.name = "label";
        label.value = "'hi'";
        rich::inspect::Field method;
        method.name = "method";
        method.is_callable = true;
        method.signature = "def method(a, b=2):";
        method.doc = "The method.";
        ins.fields = {boom, count, label, method};
        ins.methods = true;
        ic.print(rich::AnyRenderable(ins));
        std::cout << ic.export_text();
        return 0;
    } else if (test_name == "theme_push") {
        rich::ConsoleOptions l_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        std::ostringstream l_oss;
        rich::Console lc(l_oss, l_opts);
        std::tm t{};
        t.tm_hour = 21; t.tm_min = 53; t.tm_sec = 32;
        auto lo = [&t] {
            t.tm_sec += 1;
            rich::LogOptions o;
            o.time = t;
            return o;
        };
        lc.log({std::string_view("default")}, lo());
        lc.rule("sep");
        lc.push_theme(rich::Theme({{"log.time", "bold red"},
                                   {"rule.line", "bright_blue"}}));
        lc.log({std::string_view("themed")}, lo());
        lc.rule("sep");
        lc.pop_theme();
        lc.log({std::string_view("restored")}, lo());
        lc.rule("sep");
        std::cout << l_oss.str();
        return 0;
    } else if (test_name == "input_smoke") {
        // Interactive (not an oracle): piped stdin, prompt recorded, input
        // NOT recorded (Python echoes via the terminal, not the console).
        rich::ConsoleOptions io_opts{.width = 60, .record = true, .legacy_windows = false};
        std::ostringstream io_oss;
        rich::Console ic(io_oss, io_opts);
        std::string name = ic.input(std::string_view("[bold]Name?[/] "));
        std::string secret = ic.input(std::string_view("Password? "), true, true);
        std::cout << "got:[" << name << "][" << secret << "]\n";
        std::cout << ic.export_text();
        return 0;
    } else if (test_name == "capture_basic") {
        // Capture: prints inside the scope go to cap.get() — not to the
        // stream, not to the record buffer. Second half proves the captured
        // render carries SGR (force_terminal color system).
        std::ostringstream c_oss;
        rich::ConsoleOptions co{.width = 60, .record = true, .legacy_windows = false};
        rich::Console cc(c_oss, co);
        auto cap = cc.capture();
        cc.print(std::string_view("[bold]captured[/]"));
        cc.print(std::string_view("plain"));
        std::string out = cap.get() + "file[" + c_oss.str() + "]rec[" + cc.export_text() + "]";
        cc.print(std::string_view("after"));
        out += cc.export_text();
        std::ostringstream s_oss;
        rich::ConsoleOptions fo{.width = 60, .height = 25,
                                .legacy_windows = false,
                                .force_terminal = true,
                                .color_system = rich::ColorSystem::Truecolor,
                                .no_color = false};
        rich::Console cs(s_oss, fo);
        auto cap4 = cs.capture();
        cs.print(std::string_view("[bold]sgr[/]"));
        out += "sgr[" + cap4.get() + "]";
        std::cout << out;
        return 0;
    } else if (test_name == "screen_basic") {
        // Screen: shaped to width x console height — short lines padded to
        // width, tall content cropped, no trailing newline.
        std::ostringstream s_oss;
        rich::ConsoleOptions so{.width = 20, .height = 5, .record = true, .legacy_windows = false};
        rich::Console sc(s_oss, so);
        rich::Screen s1;
        s1.renderables.push_back(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{std::string("Hi"), {}}),
                               {.width = 20})));
        sc.print(rich::AnyRenderable(s1));
        rich::Screen s2;
        s2.renderables.push_back(rich::AnyRenderable(
            rich::Text{std::string("l1\nl2\nl3\nl4\nl5\nl6\nl7"), {}}));
        sc.print(rich::AnyRenderable(s2));
        std::cout << sc.export_text();
        return 0;
    } else if (test_name == "control_basic") {
        // Control bytes reach the stream only for terminals (force_terminal);
        // export_text() filters control segments, so compare stream bytes.
        // Console.control() is a no-op on dumb terminals — mirror the Python
        // _environ override by setting TERM for this process.
        set_env("TERM", "xterm-256color");
        rich::ConsoleOptions co{.width = 60, .height = 25, .record = true,
                                .legacy_windows = false,
                                .force_terminal = true,
                                .no_color = false};
        std::ostringstream o1;
        rich::Console c1(o1, co);
        c1.print(rich::AnyRenderable(rich::Control::bell()));
        c1.print(rich::AnyRenderable(rich::Control::home()));
        c1.print(rich::AnyRenderable(rich::Control::move(2, 3)));
        c1.print(rich::AnyRenderable(rich::Control::move(-1, -2)));
        c1.print(rich::AnyRenderable(rich::Control::move_to(4, 5)));
        c1.print(rich::AnyRenderable(rich::Control::move_to_column(7)));
        c1.print(rich::AnyRenderable(rich::Control::move_to_column(7, 2)));
        c1.print(rich::AnyRenderable(rich::Control::clear()));
        c1.print(rich::AnyRenderable(rich::Control::show_cursor(false)));
        c1.print(rich::AnyRenderable(rich::Control::alt_screen(true)));
        c1.print(rich::AnyRenderable(rich::Control::title(std::string("hello"))));
        c1.print(rich::AnyRenderable(
            rich::Control(std::vector<rich::ControlCode>{{rich::ControlType::EraseInLine, 2}})));
        std::string out = o1.str();
        std::ostringstream o2;
        rich::Console c2(o2, co);
        c2.control(rich::Control::move(1, 1));
        c2.control(rich::Control::home());
        out += "SEP" + o2.str();
        out += "SEPesc:" + rich::escape_control_codes(std::string("\a\b\v\f\r")) +
               "|st:" + rich::strip_control_codes(std::string("a\ab\b\fc")) + "|";
        std::cout << out;
        return 0;
    } else if (test_name == "colorfile_basic") {
        // rich._palettes + ANSI_COLOR_NAMES: Palette.match() indices, then raw
        // SGR proving the 235-entry name table end-to-end ("grey23" -> 237).
        auto q = [](const rich::Palette& p, int r, int g, int b) {
            return std::to_string(p.match(r, g, b));
        };
        std::string out;
        const auto& eb = rich::eight_bit_palette();
        const auto& st = rich::standard_palette();
        const auto& wi = rich::windows_palette();
        for (auto [r, g, b] : {std::tuple<int, int, int>{12, 34, 56}, {237, 1, 2},
                               {0, 0, 0}, {255, 255, 255}, {127, 127, 127}})
            out += q(eb, r, g, b);
        for (auto [r, g, b] : {std::tuple<int, int, int>{200, 100, 50}, {0, 0, 0},
                               {255, 255, 255}})
            out += q(st, r, g, b);
        for (auto [r, g, b] : {std::tuple<int, int, int>{12, 34, 56}, {237, 1, 2},
                               {100, 200, 100}})
            out += q(wi, r, g, b);
        out += "SEP";
        rich::ConsoleOptions s_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        std::ostringstream s_oss;
        rich::Console sc(s_oss, s_opts);
        sc.print(std::string_view("[grey23]x[/][on dark_red]y[/]"));
        sc.print(std::string_view("[deep_pink3]a[/][bright_red]b[/]"));
        std::cout << out + s_oss.str();
        return 0;
    } else if (test_name == "fileproxy_basic") {
        // rich.file_proxy.FileProxy + rich._null_file.NullFile: partial-line
        // buffering, ANSI-decoded complete lines, raw-string flush.
        rich::ConsoleOptions o{.width = 60, .record = true, .legacy_windows = false};
        std::ostringstream dummy;
        std::ostringstream wrapped;
        rich::Console c(dummy, o);
        rich::FileProxy proxy(c, wrapped);
        proxy.write("partial");
        proxy.write(" line1\n");
        proxy.write("\x1b[1mstyled\x1b[0m and \x1b[31mred\x1b[0m line2\n");
        proxy.write("two\nlines\nin one write");
        proxy.flush();
        std::string out = c.export_text();
        const rich::NullFile nf;
        out += "NF:" + std::to_string(nf.fileno()) + "," +
               std::to_string(nf.write("x")) + "," +
               std::to_string(nf.readlines().size()) + "," +
               std::to_string(nf.tell()) + "," +
               std::to_string(static_cast<int>(nf.isatty())) + "," +
               std::to_string(static_cast<int>(nf.writable())) + "," +
               std::to_string(static_cast<int>(nf.readable())) + "," +
               std::to_string(nf.seek(123));
        std::cout << out;
        return 0;
    } else if (test_name == "from_ansi_basic") {
        // rich.text.Text.from_ansi (AnsiDecoder): SGR state machine,
        // 256/truecolor colors, lenient invalid codes, CR truncation,
        // multi-line join under a base style.
        rich::ConsoleOptions o{.width = 60, .record = true, .legacy_windows = false};
        std::ostringstream dummy;
        rich::Console c(dummy, o);
        const auto base = rich::parse_style_def("italic");
        const rich::Text t = rich::Text::from_ansi(
            std::string("\x1b[1mbold\x1b[0m normal\n"
                        "\x1b[38;5;196mred8\x1b[38;2;10;20;30mrgb\x1b[0m\n"
                        "\x1b[48;5;237;99mgarbage\x1b[31;33m last\n"
                        "over\r written\n"
                        "plain"),
            base);
        c.print(rich::AnyRenderable(t));
        std::cout << c.export_text();
        return 0;
    } else if (test_name == "highlighter_basic") {
        // Raw SGR stream (force_terminal truecolor): built-in highlighters.
        // print() flattens Text (base style dropped) — spans-only output.
        rich::ConsoleOptions s_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        std::ostringstream s_oss;
        rich::Console sc(s_oss, s_opts);
        sc.print(rich::AnyRenderable(
            rich::ReprHighlighter()(
                std::string("{'name': 'apple', 'count': 1, 'ok': True, 'n': None}"))));
        sc.print(rich::AnyRenderable(
            rich::ReprHighlighter()(std::string("[1, 2.5, -3, 1.5e10, 0x1F, 2+3j]"))));
        sc.print(rich::AnyRenderable(
            rich::ReprHighlighter()(
                std::string("127.0.0.1 2001:db8::1 /foo/bar.py https://ex.org/x?a=1"))));
        sc.print(rich::AnyRenderable(rich::JSONHighlighter()(
            std::string("{\"name\": \"apple\", \"count\": 1, \"flag\": true, \"z\": null, "
                        "\"nested\": {\"a\": [1, 2]}}"))));
        sc.print(rich::AnyRenderable(
            rich::ISO8601Highlighter()(std::string("2008-08-30 17:21:59"))));
        sc.print(rich::AnyRenderable(
            rich::ISO8601Highlighter()(std::string("2008-08-30T01:45:36.123Z"))));
        sc.print(rich::AnyRenderable(
            rich::ISO8601Highlighter()(std::string("2008-W35-6"))));
        sc.print(rich::AnyRenderable(
            rich::NullHighlighter()(std::string("nothing here 123"))));
        std::cout << s_oss.str();
        return 0;
    } else if (test_name == "text_extras_basic") {
        // Full Text semantics (base style, justify, overflow HONORED):
        // console.print flattens Text, so render through render_lines —
        // the same path a container (Panel/Group) uses.
        std::ostringstream te_out;
        auto show = [&](const rich::text::Text& t, size_t w) {
            rich::ConsoleOptions o{.width = w, .height = 25, .record = false,
                                   .legacy_windows = false,
                                   .force_terminal = true,
                                   .color_system = rich::ColorSystem::Truecolor,
                                   .no_color = false};
            std::ostringstream dummy;
            rich::Console c2(dummy, o);
            auto lines = c2.render_lines({rich::AnyRenderable(t)},
                                         rich::Options{.width = w}, nullptr, false);
            for (auto& line : lines) {
                for (auto& s : line) {
                    std::string sg =
                        rich::style_sgr(s.style, rich::ColorSystem::Truecolor, false);
                    if (sg.empty()) te_out << s.text;
                    else te_out << sg << s.text << "\x1b[0m";
                }
                te_out << "\n";
            }
        };
        {
            auto t = rich::text::Text("the quick brown fox jumps over the lazy dog");
            t.set_justify(rich::text::Justify::Full);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("the quick brown fox jumps over the lazy dog");
            t.set_justify(rich::text::Justify::Full);
            t.stylize(std::string("bold"), 0, 20);
            show(t, 40);
        }
        {
            auto t = rich::text::Text(
                "the quick brown fox jumps over the lazy dog",
                rich::parse_style_def("red"));
            t.set_justify(rich::text::Justify::Full);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("hi");
            t.set_justify(rich::text::Justify::Center);
            t.stylize(std::string("bold"), 0, 2);
            show(t, 10);
        }
        {
            auto t = rich::text::Text("hi");
            t.set_justify(rich::text::Justify::Right);
            t.stylize(std::string("italic"), 0, 2);
            show(t, 10);
        }
        {
            auto t = rich::text::Text("hi");
            t.set_justify(rich::text::Justify::Left);
            t.stylize(std::string("underline"), 1, 2);
            show(t, 10);
        }
        {
            auto t = rich::text::Text("hi", rich::parse_style_def("red"));
            t.stylize(std::string("bold"), 0, 1);
            show(t, 10);
        }
        {
            auto t = rich::text::Text("helloxxxxxxxxxxxxx world");
            t.set_overflow(rich::text::Overflow::Ellipsis);
            t.stylize(std::string("red"), 0, 5);
            show(t, 12);
        }
        {
            auto t = rich::text::Text("helloxxxxxxxxxxxxx world");
            t.set_overflow(rich::text::Overflow::Crop);
            t.stylize(std::string("red"), 0, 5);
            show(t, 12);
        }
        {
            auto t = rich::text::Text("xxxxxxxxxxxxxxxxxxxxx yyy");
            t.set_overflow(rich::text::Overflow::Fold);
            t.stylize(std::string("blue"), 0, 5);
            show(t, 10);
        }
        {
            auto t = rich::text::Text(std::string("ab\ncd"));
            t.stylize(std::string("bold"), 0, 4);
            show(t, 20);
        }
        {
            auto t = rich::text::Text(std::string("a\tbb"));
            t.stylize(std::string("bold"), 1, 3);
            show(t, 20);
        }
        show(rich::text::Text(std::string("a\tbb")), 20);
        show(rich::text::Text::assemble({
                   rich::text::Text::Part("he", rich::parse_style_def("bold")),
                   rich::text::Text::Part("llo", rich::parse_style_def("italic")),
                   rich::text::Text::Part(" world")}),
             20);
        show(rich::text::Text::styled("abc", rich::parse_style_def("bold red")), 20);
        {
            auto t = rich::text::Text("apple banana");
            t.highlight_regex(std::string("(?P<f>\\w+) (?P<s>\\w+)"),
                              std::string("green"), std::string("t."));
            show(t, 20);
        }
        {
            auto t = rich::text::Text(std::string("abc   \n  def  "));
            t.stylize(std::string("bold"), 0, 3);
            show(t, 20);
        }
        {
            auto t = rich::text::Text("the  quick fox");
            t.set_justify(rich::text::Justify::Full);
            show(t, 20);
        }
        std::cout << te_out.str();
        return 0;
    } else if (test_name == "text_advanced") {
        // Advanced Text public API (rich 15.0.0): mutate a Text, then
        // render through render_lines (full base-style/justify semantics,
        // raw SGR) — console.print would flatten the base style.
        std::ostringstream ta_out;
        auto show = [&](const rich::text::Text& t, size_t w) {
            rich::ConsoleOptions o{.width = w, .height = 25, .record = false,
                                   .legacy_windows = false,
                                   .force_terminal = true,
                                   .color_system = rich::ColorSystem::Truecolor,
                                   .no_color = false};
            std::ostringstream dummy;
            rich::Console c2(dummy, o);
            auto lines = c2.render_lines({rich::AnyRenderable(t)},
                                         rich::Options{.width = w}, nullptr, false);
            for (auto& line : lines) {
                for (auto& s : line) {
                    std::string sg =
                        rich::style_sgr(s.style, rich::ColorSystem::Truecolor, false);
                    if (sg.empty()) ta_out << s.text;
                    else ta_out << sg << s.text << "\x1b[0m";
                }
                ta_out << "\n";
            }
        };
        {
            auto t = rich::text::Text("  hello   ");
            t.rstrip();
            show(t, 40);
        }
        {
            auto t = rich::text::Text("abcdef");
            t.set_length(3);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("abcdef");
            t.set_length(10);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("abcde   ");
            t.stylize(std::string("bold"), 0, 5);
            t.rstrip_end(6);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("abcdefghij");
            t.stylize(std::string("red"), 2, 8);
            t.right_crop(4);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("foo-bar");
            t.stylize(std::string("green"), 0, 3);
            t.remove_suffix("-bar");
            show(t, 40);
        }
        {
            auto t = rich::text::Text("hi");
            t.stylize(std::string("bold"), 0, 2);
            t.pad(2, "*");
            show(t, 40);
        }
        show(rich::text::Text("abc").align(rich::text::Justify::Left, 12, "."), 40);
        show(rich::text::Text("abc").align(rich::text::Justify::Center, 11, "."), 40);
        show(rich::text::Text("abc").align(rich::text::Justify::Right, 12, "."), 40);
        {
            auto t = rich::text::Text("hello world this is long");
            t.truncate(10);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("hello world this is long");
            t.truncate(10, rich::text::Overflow::Crop);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("hello world this is long");
            t.truncate(10, rich::text::Overflow::Ellipsis);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("abc");
            t.truncate(8, std::nullopt, true);
            show(t, 40);
        }
        {
            // héllo wörld wide
            auto t = rich::text::Text(
                std::string("h\xC3\xA9llo w\xC3\xb6rld wide"));
            t.stylize(std::string("red"), 0, 3);
            t.truncate(8, rich::text::Overflow::Ellipsis);
            show(t, 40);
        }
        {
            auto t = rich::text::Text(std::string("a\nbb\nccc\ndddd"));
            t.stylize(std::string("bold"), 1, 7);
            for (const auto& line : t.split()) show(line, 40);
        }
        {
            auto t = rich::text::Text(std::string("x=1\ny=2"));
            for (const auto& line : t.split("\n", true, false)) show(line, 40);
        }
        {
            auto t = rich::text::Text(std::string("a\nb\n"));
            for (const auto& line : t.split("\n", false, true)) show(line, 40);
        }
        {
            auto t = rich::text::Text("abcdefghij");
            t.stylize(std::string("italic"), 3, 7);
            for (const auto& line : t.divide({4, 7})) show(line, 40);
        }
        {
            // 你好world
            auto t = rich::text::Text(
                std::string("\xE4\xBD\xA0\xE5\xA5\xBDworld"));
            t.stylize(std::string("red"), 0, 2);
            for (const auto& line : t.divide({2, 4})) show(line, 40);
        }
        {
            auto sep = rich::text::Text(" | ", rich::parse_style_def("red"));
            show(sep.join({rich::text::Text("a"), rich::text::Text("bb"),
                           rich::text::Text("ccc")}),
                 40);
        }
        {
            auto empty = rich::text::Text();
            auto bx = rich::text::Text("x", rich::parse_style_def("blue"));
            show(empty.join({bx, rich::text::Text("y")}), 40);
        }
        {
            auto t = rich::text::Text(std::string("a\tbb\tcc"));
            t.stylize(std::string("bold"), 0, 6);
            t.expand_tabs();
            show(t, 40);
        }
        {
            auto t = rich::text::Text(std::string("l1\n\tl2\t\tend"));
            t.expand_tabs(4);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("the THE the fox the");
            const size_t n = t.highlight_words({"the"}, std::string("red"));
            show(t, 40);
            ta_out << "count=" << n << "\n";
        }
        {
            auto t = rich::text::Text("Foo bar FooBar foo");
            const size_t n =
                t.highlight_words({"foo", "FooBar"}, std::string("green"), false);
            show(t, 40);
            ta_out << "count=" << n << "\n";
        }
        {
            auto t = rich::text::Text("abcdef");
            t.stylize(std::string("red"), 1, 3);
            t.stylize(std::string("bold"), 2, 5);
            for (long long off : {0, 1, 2, 3, 5, -1})
                show(rich::text::Text::styled(
                         "X", t.get_style_at_offset(console, off)),
                     40);
        }
        {
            auto t = rich::text::Text("abc", rich::parse_style_def("red"));
            t.extend_style(3);
            show(t, 40);
        }
        {
            auto t = rich::text::Text("pre ");
            t.append_tokens(
                {rich::text::Text::Part("mid", rich::parse_style_def("bold")),
                 rich::text::Text::Part("plain")});
            show(t, 40);
        }
        {
            auto src = rich::text::Text("abcdef");
            src.stylize(std::string("magenta"), 1, 4);
            auto dst = rich::text::Text("abcdef");
            dst.copy_styles(src);
            show(dst, 40);
        }
        {
            auto t = rich::text::Text("abcdefghijklmn");
            t.stylize(std::string("yellow"), 4, 12);
            t.set_plain("abcde");
            show(t, 40);
        }
        {
            auto t = rich::text::Text(
                std::string("def f():\n    a = 1\n    if a:\n        b = 2\n\n    c = 3\n"));
            show(t.with_indent_guides(), 40);
        }
        {
            auto t = rich::text::Text(std::string("x = 1\n    y = 2\n"));
            show(t.with_indent_guides(4), 40);
        }
        for (const auto& line : rich::text::Text(std::string("hello\nworld")).fit(4))
            show(line, 40);
        ta_out << "indent="
               << rich::text::Text(std::string("    a\n        b\n  c"))
                      .detect_indentation()
               << "\n";
        ta_out << "indent="
               << rich::text::Text(std::string("abc\n  def")).detect_indentation()
               << "\n";
        {
            auto t = rich::text::Text("xy", rich::parse_style_def("cyan"));
            t.set_justify(rich::text::Justify::Center);
            auto cp = t.copy();
            cp.append(std::string_view("z"));
            show(cp, 20);
            auto bc = t.blank_copy("qq");
            bc.stylize(std::string("bold"), 0, 2);
            show(bc, 20);
        }
        std::cout << ta_out.str();
        return 0;
    } else if (test_name == "table_extras") {
        // show_footer / caption / row_styles (geometry) / expand /
        // add_section. Box pinned to ROUNDED on both sides (Python 15.0.0
        // default is HEAVY_HEAD; the C++ default stays ROUNDED by design).
        auto show_table = [&](rich::table::Table t) {
            std::ostringstream oss;
            rich::ConsoleOptions o{.width = 60, .record = true,
                                   .legacy_windows = false};
            rich::Console c(oss, o);
            c.print(rich::AnyRenderable(std::move(t)));
            std::cout << c.export_text();
        };
        {
            rich::table::Table t;
            t.add_column("Name", "nm");
            t.add_column("Age", "ag", rich::table::Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            t.show_footer(true);
            show_table(std::move(t));
        }
        {
            rich::table::Table t;
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            t.caption("My Caption");
            show_table(std::move(t));
        }
        {
            rich::table::Table t;
            t.row_styles({rich::parse_style_def("dim"),
                          rich::parse_style_def("bold")});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            t.add_row({"5", "6"});
            show_table(std::move(t));
        }
        {
            rich::table::Table t(rich::table::TableOptions{.expand = true});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            show_table(std::move(t));
        }
        {
            rich::table::Table t;
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_section();
            t.add_row({"3", "4"});
            show_table(std::move(t));
        }
        {
            rich::table::Table t(
                rich::table::TableOptions{.expand = true, .box = rich::box::SQUARE});
            t.add_column("A");
            t.add_column("B");
            t.add_column("C");
            t.add_row({"x", "y", "z"});
            show_table(std::move(t));
        }
        return 0;
    } else if (test_name == "box_variants") {
        // All 19 box variants of rich 15.0.0 (glyphs 1:1 in box.h): each
        // table renders head_* edges, head_row separator, mid rows, row
        // separator (section), foot_row separator, foot_* footer row.
        static const rich::box::Box boxes[] = {
            rich::box::ASCII, rich::box::ASCII2, rich::box::ASCII_DOUBLE_HEAD,
            rich::box::SQUARE, rich::box::SQUARE_DOUBLE_HEAD, rich::box::MINIMAL,
            rich::box::MINIMAL_HEAVY_HEAD, rich::box::MINIMAL_DOUBLE_HEAD,
            rich::box::SIMPLE, rich::box::SIMPLE_HEAD, rich::box::SIMPLE_HEAVY,
            rich::box::HORIZONTALS, rich::box::ROUNDED, rich::box::HEAVY,
            rich::box::HEAVY_EDGE, rich::box::HEAVY_HEAD, rich::box::DOUBLE,
            rich::box::DOUBLE_EDGE, rich::box::MARKDOWN};
        for (auto b : boxes) {
            std::ostringstream oss;
            rich::ConsoleOptions o{.width = 60, .record = true,
                                   .legacy_windows = false};
            rich::Console c(oss, o);
            rich::table::Table t(
                rich::table::TableOptions{.box = b, .show_footer = true});
            t.add_column("Name", "nm");
            t.add_column("Age", "ag", rich::table::Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_section();
            t.add_row({"Bob", "25"});
            c.print(rich::AnyRenderable(t));
            std::cout << c.export_text();
        }
        return 0;
    } else if (test_name == "table_advanced") {
        // Table advanced parameters (rich 15.0.0): styles (forced-terminal
        // SGR console), plain-headed boxes, show_edge/show_lines/leading,
        // padding/pad_edge/collapse_padding, table width/min_width, column
        // width/ratio/min_width/max_width, no_wrap (+crop/ellipsis),
        // vertical alignment, Table::grid, end_section, long-cell wrap.
        // Boxes pinned explicitly (C++ default stays box::ROUNDED).
        using namespace rich::table;
        std::string out;
        // SGR style cases: a force_terminal truecolor console; the recorded
        // segments are emitted per-segment with style_sgr (same verified
        // pattern as text_advanced — Python's console emits the same bytes).
        {
            rich::ConsoleOptions o{.width = 60, .height = 25, .record = true,
                                   .legacy_windows = false,
                                   .force_terminal = true,
                                   .color_system = rich::ColorSystem::Truecolor,
                                   .no_color = false};
            auto emit2 = [&](Table t) {
                std::ostringstream dummy;
                rich::Console c2(dummy, o);
                c2.print(rich::AnyRenderable(std::move(t)));
                for (const auto& s : c2.recorded_segments()) {
                    std::string sg =
                        rich::style_sgr(s.style, rich::ColorSystem::Truecolor, false);
                    if (sg.empty())
                        out += s.text;
                    else
                        out += sg + s.text + "\x1b[0m";
                }
            };
            {
                TableOptions topt;
                topt.title = "T";
                topt.style = "red";
                topt.border_style = "blue";
                topt.header_style = "green";
                topt.footer_style = "cyan";
                topt.show_footer = true;
                Table t(topt);
                ColumnOptions col;
                col.header = "Name";
                col.style = "magenta";
                t.add_column(col);
                t.add_column("Age", Justify::Right);
                t.add_row({"Alice", "30"});
                t.add_row({"Bob", "25"}, rich::parse_style_def("on grey23"));
                emit2(std::move(t));
            }
            {
                TableOptions topt;
                topt.title = "TT";
                topt.title_justify = Justify::Left;
                topt.caption = "CC";
                topt.caption_justify = Justify::Right;
                topt.title_style = "bright_red";
                topt.caption_style = "bright_green";
                Table t(topt);
                t.row_styles({rich::parse_style_def("dim"),
                              rich::parse_style_def("bold")});
                ColumnOptions col;
                col.header = "A";
                col.header_style = "yellow";
                col.footer_style = "magenta";
                t.add_column(col);
                ColumnOptions colb;
                colb.header = "B";
                colb.style = "bright_cyan";
                t.add_column(colb);
                t.add_row({"1", "2"});
                t.add_row({"3", "4"});
                t.show_footer(true);
                emit2(std::move(t));
            }
        }
        auto show = [&](Table t) {
            std::ostringstream oss;
            rich::ConsoleOptions o{.width = 60, .record = true,
                                   .legacy_windows = false};
            rich::Console c(oss, o);
            c.print(rich::AnyRenderable(std::move(t)));
            out += c.export_text();
        };
        // -- plain-headed boxes
        {
            Table t(TableOptions{.show_header = false});
            t.add_column("Name");
            t.add_column("Age", Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.box = rich::box::HEAVY_HEAD, .show_header = false});
            t.add_column("Name");
            t.add_column("Age", Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.box = rich::box::HEAVY_HEAD});
            t.add_column("Name");
            t.add_column("Age", Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        // -- show_edge=False / show_lines / leading
        {
            Table t(TableOptions{.show_edge = false});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.show_lines = true});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            t.add_row({"5", "6"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.leading = 2});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            show(std::move(t));
        }
        // -- padding variants
        {
            Table t(TableOptions{.padding_top = 1, .padding_right = 1,
                                 .padding_bottom = 1, .padding_left = 1});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.pad_edge = false, .collapse_padding = true,
                                 .padding_top = 1, .padding_right = 1,
                                 .padding_bottom = 1, .padding_left = 1});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            t.add_row({"3", "4"});
            show(std::move(t));
        }
        // -- table width / min_width (width implies expand)
        {
            Table t(TableOptions{.width = 30});
            t.add_column("Name");
            t.add_column("Age", Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.min_width = 50});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"});
            show(std::move(t));
        }
        // -- column width / ratio / min_width / max_width
        {
            Table t;
            ColumnOptions col;
            col.header = "Name";
            col.width = 6;
            t.add_column(col);
            t.add_column("Age", Justify::Right);
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        {
            Table t(TableOptions{.expand = true});
            ColumnOptions col;
            col.header = "A";
            col.ratio = 1;
            t.add_column(col);
            ColumnOptions colb;
            colb.header = "B";
            colb.ratio = 2;
            t.add_column(colb);
            t.add_row({"1", "2"});
            t.add_row({"33", "444"});
            show(std::move(t));
        }
        {
            Table t;
            ColumnOptions col;
            col.header = "A";
            col.min_width = 4;
            t.add_column(col);
            ColumnOptions colb;
            colb.header = "B";
            colb.max_width = 5;
            t.add_column(colb);
            t.add_row({"1", "23456789"});
            t.add_row({"3", "4"});
            show(std::move(t));
        }
        // -- no_wrap columns (ellipsis and crop)
        {
            Table t;
            ColumnOptions col;
            col.header = "Long";
            col.no_wrap = true;
            t.add_column(col);
            t.add_column("Other");
            t.add_row({"This is a very long header", "x"});
            t.add_row({"short", "y"});
            show(std::move(t));
        }
        {
            Table t;
            ColumnOptions col;
            col.header = "Long";
            col.no_wrap = true;
            col.overflow = "crop";
            t.add_column(col);
            t.add_column("Other");
            t.add_row({"Another long header text here", "x"});
            t.add_row({"short", "y"});
            show(std::move(t));
        }
        // -- vertical alignment with multiline cells
        {
            Table t;
            ColumnOptions col;
            col.header = "A";
            col.vertical = VerticalAlign::Middle;
            t.add_column(col);
            ColumnOptions colb;
            colb.header = "B";
            colb.vertical = VerticalAlign::Bottom;
            t.add_column(colb);
            t.add_row({"top\nsecond", "single"});
            t.add_row({"a", "line1\nline2\nline3"});
            show(std::move(t));
        }
        // -- Table::grid (box=None: no padding, no lines)
        {
            Table t = Table::grid({"Name", "Age"});
            t.add_row({"Alice", "30"});
            t.add_row({"Bob", "25"});
            show(std::move(t));
        }
        // -- end_section (per-row and add_section)
        {
            Table t;
            t.add_column("A");
            t.add_column("B");
            t.add_row({"1", "2"}, {}, true);
            t.add_row({"3", "4"});
            t.add_row({"5", "6"});
            t.add_section();
            t.add_row({"7", "8"});
            show(std::move(t));
        }
        // -- long-cell wrap with default ellipsis
        {
            Table t(TableOptions{.width = 24});
            t.add_column("A");
            t.add_column("B");
            t.add_row({"the quick brown fox jumps", "over the lazy dog here"});
            show(std::move(t));
        }
        std::cout << out;
        return 0;
    } else if (test_name == "layout_tree") {
        // Layout.tree() (hierarchy as a Tree of grid-table summary labels),
        // named region lookup (get) + update(), and invisible children
        // (excluded from rendering, present in tree()).
        rich::ConsoleOptions t_opts{.width = 60, .height = 25, .record = true,
                                    .legacy_windows = false};
        std::ostringstream t_oss;
        rich::Console t_console(t_oss, t_opts);
        using rich::layout::Layout;
        using rich::layout::LayoutOptions;
        auto text = [](const char* s) {
            return rich::AnyRenderable(rich::Text{std::string(s)});
        };
        {
            Layout root;
            std::vector<Layout> col;
            col.push_back(Layout(LayoutOptions{.name = "header", .size = 3}));
            col.push_back(Layout(LayoutOptions{.name = "main"}));
            col.push_back(Layout(LayoutOptions{.name = "footer", .size = 10}));
            root.split_column(std::move(col));
            std::vector<Layout> row;
            row.push_back(Layout(LayoutOptions{.name = "side"}));
            row.push_back(Layout(LayoutOptions{.name = "body", .ratio = 2}));
            root.get("main").split_row(std::move(row));
            std::vector<Layout> b;
            b.push_back(Layout(LayoutOptions{.name = "content", .ratio = 2}));
            b.push_back(Layout(LayoutOptions{.name = "s2"}));
            root.get("body").split_row(std::move(b));
            std::vector<Layout> s;
            s.push_back(Layout(LayoutOptions{.name = "top"}));
            s.push_back(Layout(LayoutOptions{.name = "middle"}));
            s.push_back(Layout(LayoutOptions{.name = "bottom"}));
            root.get("s2").split_column(std::move(s));
            t_console.print(rich::AnyRenderable(root.tree()));
        }
        {
            Layout root;
            std::vector<Layout> col;
            col.push_back(Layout(text("AAA"), LayoutOptions{.name = "top", .size = 2}));
            col.push_back(Layout(text("BBB"), LayoutOptions{.name = "bottom", .size = 2}));
            root.split_column(std::move(col));
            t_console.print(rich::AnyRenderable(root));
            root.get("bottom").update(text("UPDATED-CONTENT"));
            t_console.print(rich::AnyRenderable(root));
        }
        {
            Layout root;
            std::vector<Layout> row;
            row.push_back(Layout(text("V"), LayoutOptions{.name = "vis"}));
            row.push_back(Layout(LayoutOptions{.name = "hidden", .visible = false}));
            root.split_row(std::move(row));
            t_console.print(rich::AnyRenderable(root.tree()));
            t_console.print(rich::AnyRenderable(root));
        }
        std::cout << t_console.export_text();
        return 0;
    } else if (test_name == "panel_extras") {
        // subtitle / style / border_style / expand / fit / height — raw SGR
        // (styles are byte-visible; geometry covers expand/fit/height).
        std::ostringstream p_oss;
        rich::ConsoleOptions p_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        rich::Console pc(p_oss, p_opts);
        auto pt = [](const char* s) { return rich::AnyRenderable(rich::Text{std::string(s), {}}); };
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("Hello World"),
                                                        rich::panel::PanelOptions{.style = "red"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("Content here"),
                                                        rich::panel::PanelOptions{.subtitle = "Subtitle", .style = "dim"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel::fit(pt("Short"))));
        pc.print(rich::AnyRenderable(rich::panel::Panel::fit(pt("Shorter content"),
                                                             rich::panel::PanelOptions{.title = "FitTitle"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("X"),
                                                        rich::panel::PanelOptions{.width = 30, .subtitle = "Sub"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("Line"),
                                                        rich::panel::PanelOptions{.height = 6, .title = "H"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("A"),
                                                        rich::panel::PanelOptions{.style = "bold", .border_style = "red"})));
        pc.print(rich::AnyRenderable(rich::panel::Panel(pt("No Style Plain"))));
        std::cout << p_oss.str();
        return 0;
    } else if (test_name == "rule_extras") {
        // characters / style / align — raw SGR (dash style is byte-visible).
        std::ostringstream r_oss;
        rich::ConsoleOptions r_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        rich::Console rc(r_oss, r_opts);
        rc.print(rich::AnyRenderable(rich::Rule{std::string("My Rule"), 0}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, "*"}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, std::string("\xe2\x94\x81")}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, {}, "red"}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, {}, "bold"}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, {}, {}, rich::Rule::Align::Left}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("X"), 0, {}, {}, rich::Rule::Align::Right}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string(), 0, "*"}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string(50, 'A'), 0}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string(50, 'B'), 0, {}, {}, rich::Rule::Align::Left}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string(50, 'C'), 0, {}, {}, rich::Rule::Align::Right}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("[bold]Bold[/]"), 0}));
        rc.print(rich::AnyRenderable(rich::Rule{std::string("Mix"), 0, "--", "green"}));
        std::cout << r_oss.str();
        return 0;
    } else if (test_name == "tree_extras") {
        // guide_style / expanded / hide_root — raw SGR (guide colors are
        // byte-visible; theme tree/tree.line are null on both sides).
        std::ostringstream t_oss;
        rich::ConsoleOptions t_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        rich::Console tc(t_oss, t_opts);
        using TO = rich::tree::Tree::Options;
        {
            rich::tree::Tree t(std::string("root"));
            auto& a = t.add(std::string("alpha"));
            a.add(std::string("alpha-1"));
            a.add(std::string("alpha-2"));
            t.add(std::string("beta"));
            t.add(std::string("gamma"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("root"), TO{.guide_style = std::string("red")});
            t.add(std::string("a"));
            t.add(std::string("b"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("root"), TO{.guide_style = std::string("bold")});
            t.add(std::string("a")).add(std::string("a-1"));
            t.add(std::string("b"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("root"));
            auto& a = t.add(std::string("alpha"), TO{.expanded = false});
            a.add(std::string("hidden-1"));
            a.add(std::string("hidden-2"));
            t.add(std::string("beta"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("root"), TO{.hide_root = true});
            t.add(std::string("a"));
            t.add(std::string("b"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("[bold]root[/]"), TO{.style = std::string("green")});
            auto& c1 = t.add(std::string("child"), TO{.guide_style = std::string("magenta")});
            c1.add(std::string("grand"));
            t.add(std::string("leaf"));
            tc.print(rich::AnyRenderable(t));
        }
        {
            rich::tree::Tree t(std::string("only"));
            t.add(std::string("kid"));
            tc.print(rich::AnyRenderable(t));
        }
        std::cout << t_oss.str();
        return 0;
    } else if (test_name == "columns_extras") {
        // expand / equal / column_first / right_to_left / width / title /
        // padding — raw SGR (str items pass through console.render_str in
        // Python, so the 18-digit items are auto-highlighted by the default
        // ReprHighlighter; C++ applies the same ReprHighlighter directly).
        std::ostringstream t_oss;
        rich::ConsoleOptions t_opts{.width = 60, .height = 25, .record = false,
                                    .legacy_windows = false,
                                    .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false};
        rich::Console tc(t_oss, t_opts);
        using CO = rich::decorator::Columns::Options;
        auto items3 = []() {
            std::vector<rich::AnyRenderable> v;
            for (auto s : {"aaaa", "bb", "cccccccc"})
                v.push_back(rich::AnyRenderable(rich::Text{std::string(s), {}}));
            return v;
        };
        auto items6 = []() {
            std::vector<rich::AnyRenderable> v;
            for (auto s : {"i1", "i2", "i3", "i4", "i5", "i6"})
                v.push_back(rich::AnyRenderable(rich::Text{std::string(s), {}}));
            return v;
        };
        auto items5x18 = []() {
            std::vector<rich::AnyRenderable> v;
            for (int n = 1; n <= 5; ++n)
                v.push_back(rich::AnyRenderable(
                    rich::ReprHighlighter()(std::string(18, '0' + n))));
            return v;
        };
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3())));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3(), CO{.expand = true})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3(), CO{.equal = true})));
        tc.print(
            rich::AnyRenderable(rich::decorator::Columns(items6(), CO{.column_first = true})));
        tc.print(rich::AnyRenderable(
            rich::decorator::Columns(items6(), CO{.expand = true, .column_first = true})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items5x18())));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(
            items3(), CO{.align = rich::decorator::Columns::Align::Right})));
        {
            auto itemsMix = []() {
                std::vector<rich::AnyRenderable> v;
                for (auto ch : {'a', 'b', 'c', 'd', 'e', 'f'})
                    v.push_back(rich::AnyRenderable(rich::Text{std::string(12, ch), {}}));
                for (auto s : {"gg", "hh"})
                    v.push_back(rich::AnyRenderable(rich::Text{std::string(s), {}}));
                return v;
            };
            tc.print(rich::AnyRenderable(rich::decorator::Columns(
                itemsMix(), CO{.align = rich::decorator::Columns::Align::Right})));
            tc.print(rich::AnyRenderable(rich::decorator::Columns(
                itemsMix(), CO{.align = rich::decorator::Columns::Align::Center})));
        }
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3(), CO{.title = "Titled"})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3(), CO{.width = 6})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(items3(), CO{.right_to_left = true})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(
            items3(), CO{.pad_top = 1, .pad_right = 2, .pad_bottom = 1, .pad_left = 2})));
        tc.print(rich::AnyRenderable(rich::decorator::Columns(
            items3(),
            CO{.pad_top = 1, .pad_right = 2, .pad_bottom = 1, .pad_left = 2, .expand = true})));
        {
            std::vector<rich::AnyRenderable> styled;
            styled.push_back(rich::AnyRenderable(
                rich::Text{std::string("aaaa"), tc.get_style("red")}));
            styled.push_back(rich::AnyRenderable(
                rich::Text{std::string("bb"), tc.get_style("bold green")}));
            styled.push_back(rich::AnyRenderable(
                rich::Text{std::string("cccccccc"), tc.get_style("cyan")}));
            tc.print(rich::AnyRenderable(rich::decorator::Columns(std::move(styled))));
        }
        std::cout << t_oss.str();
        return 0;
    } else if (test_name == "progress_extras") {
        // Progress custom columns + pulse + transfer mode — mirrors the
        // Python oracle: record console, explicit no_color=false (pulse
        // renders all-bar segments), frozen clocks.
        std::ostringstream t_oss;
        auto render_prog = [&](const rich::progress::Progress& p, double now) {
            rich::ConsoleOptions o{.width = 60, .height = 25, .record = true,
                                   .legacy_windows = false, .no_color = false};
            std::ostringstream pc_oss;
            rich::Console pc(pc_oss, o);
            auto segs = p.render(pc, rich::Options{.width = 60}, now);
            for (auto& s : segs) t_oss << s.text;
        };

        // (a) default columns, frozen clock: single sample -> no speed/ETA.
        {
            rich::progress::Progress p;
            int t1 = p.add_task("Downloading", 100, 0, true, true, 100.0);
            int t2 = p.add_task("Processing", 200, 0, true, true, 100.0);
            rich::progress::Progress::Update u;
            u.completed = 42;
            p.update(t1, u, 100.0);
            u.completed = 137;
            p.update(t2, u, 100.0);
            render_prog(p, 100.0);
        }

        // (b) rolling speed: samples (105, 42), (110, 42) -> 8.4 it/s ->
        // ETA ceil(16 / 8.4) = 2 -> "0:00:02".
        {
            rich::progress::Progress p;
            int t1 = p.add_task("Downloading", 100, 0, true, true, 100.0);
            int t2 = p.add_task("Processing", 200, 0, true, true, 100.0);
            rich::progress::Progress::Update u;
            u.completed = 42;
            p.update(t1, u, 105.0);
            u.completed = 137;
            p.update(t2, u, 105.0);
            u.completed = 84;
            p.update(t1, u, 110.0);
            render_prog(p, 110.0);
        }

        // (c) pulse: unstarted task + total=None task.
        {
            rich::progress::Progress p;
            int t1 = p.add_task("Waiting", std::nullopt, 0, true, false, 3.5);
            int t2 = p.add_task("Started", 50, 0, true, true, 0.0);
            rich::progress::Progress::Update u;
            u.completed = 10;
            p.update(t2, u, 0.0);
            render_prog(p, 3.5);
        }

        // (d) transfer columns.
        {
            std::vector<rich::progress::Progress::AnyColumn> cols = {
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::SpinnerColumn>(
                        rich::progress::SpinnerColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TextColumn>(
                        rich::progress::TextColumn(
                            "[progress.description]{task.description}"))),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::BarColumn>(
                        rich::progress::BarColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TaskProgressColumn>(
                        rich::progress::TaskProgressColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::FileSizeColumn>(
                        rich::progress::FileSizeColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TransferSpeedColumn>(
                        rich::progress::TransferSpeedColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TimeRemainingColumn>(
                        rich::progress::TimeRemainingColumn())),
            };
            rich::progress::Progress p(cols, false, 30.0);
            int t = p.add_task("Downloading file", 1500000, 0, true, true, 0.0);
            rich::progress::Progress::Update u;
            u.completed = 750000;
            p.update(t, u, 60.0);
            render_prog(p, 60.0);
        }

        // (e) str column + elapsed + total filesize + MofN + download +
        // compact elapsed-when-finished ETA; expand=True.
        {
            std::vector<rich::progress::Progress::AnyColumn> cols = {
                rich::progress::Progress::AnyColumn::of_text("{task.description}"),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TimeElapsedColumn>(
                        rich::progress::TimeElapsedColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TotalFileSizeColumn>(
                        rich::progress::TotalFileSizeColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::MofNCompleteColumn>(
                        rich::progress::MofNCompleteColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::DownloadColumn>(
                        rich::progress::DownloadColumn())),
                rich::progress::Progress::AnyColumn::of(
                    std::make_shared<rich::progress::TimeRemainingColumn>(
                        rich::progress::TimeRemainingColumn(true, true))),
            };
            rich::progress::Progress p(cols, true, 30.0);
            int t1 = p.add_task("Copy", 2500000, 0, true, true, 0.0);
            int t2 = p.add_task("Done", 8, 0, true, true, 0.0);
            rich::progress::Progress::Update u;
            u.completed = 1250000;
            p.update(t1, u, 30.0);
            p.advance(t2, 8, 30.0);
            render_prog(p, 30.0);
        }
        std::cout << t_oss.str();
        return 0;
    } else if (test_name == "progress_open") {
        // Progress.open() / wrap_file() / refresh() — mirrors the Python
        // oracle: file tracking + live-display session semantics on record
        // consoles (final frame at stop(); +1 newline when force_terminal;
        // none when disabled; invalid_argument without total).
        std::ostringstream p_oss;
        rich::ConsoleOptions p_opts{.width = 60, .height = 25, .record = true,
                                    .legacy_windows = false};
        rich::Console p_console(p_oss, p_opts);
        auto clock = std::make_shared<double>(0.0);
        auto get_time = [clock] { return *clock; };
        rich::progress::Progress prog;
        prog.set_console(&p_console);
        prog.set_get_time(get_time);
        std::string d5;
        for (int i = 0; i < 5; ++i) d5 += "hello world\nsecond line\n";
        // (a) method wrap_file: full read, then render the task table.
        {
            auto ss = std::make_shared<std::istringstream>(d5);
            auto buf = std::shared_ptr<std::streambuf>(ss, ss->rdbuf());
            auto reader = prog.wrap_file(buf, static_cast<double>(d5.size()));
            auto chunk = reader.read();
            assert(chunk == d5);
            p_console.print(rich::AnyRenderable(prog));
        }
        // (b) method open (rb): total from the file size, partial read + seek.
        {
            const std::filesystem::path tmp =
                std::filesystem::temp_directory_path() / "richcpp_prog_oracle.txt";
            {
                std::ofstream of(tmp, std::ios::binary);
                of << d5;
            }
            auto r2 = prog.open(tmp.string(), "rb");
            auto half = r2.read(60);
            assert(half == d5.substr(0, 60));
            r2.seek(12);
            *clock = 1.0;
            p_console.print(rich::AnyRenderable(prog));
            r2.close();
            std::filesystem::remove(tmp);
        }
        // (c) module-level wrap_file context manager (DownloadColumn);
        // the final frame renders at context exit.
        {
            auto ss = std::make_shared<std::istringstream>(d5);
            auto buf = std::shared_ptr<std::streambuf>(ss, ss->rdbuf());
            auto ctx = rich::progress::wrap_file(
                buf, static_cast<double>(d5.size()), &p_console, "Reading...",
                false, get_time);
            auto line = ctx.reader().readline();
            assert(line == "hello world\n");
            auto rest = ctx.reader().read();
            assert(rest == d5.substr(12));
        }
        // (d) live-display session on a forced-terminal record console:
        // start/refresh emit nothing; stop renders the final frame plus a
        // trailing newline (console.line()). The oracle returns the raw
        // stream contents (Python sink3.getvalue()), appended after the
        // recorded text of the shared console.
        std::string d_out;
        {
            std::ostringstream f_oss;
            rich::ConsoleOptions f_opts{.width = 60, .height = 25,
                                        .record = true, .legacy_windows = false,
                                        .force_terminal = true,
                                        .no_color = true};
            rich::Console f_console(f_oss, f_opts);
            auto clock2 = std::make_shared<double>(100.0);
            rich::progress::Progress p2;
            p2.set_console(&f_console);
            p2.set_get_time([clock2] { return *clock2; });
            int t = p2.add_task("Reading", 100, 0, true, true, 100.0);
            p2.start();
            *clock2 = 105.0;
            p2.advance(t, 40, 105.0);
            p2.refresh();
            *clock2 = 110.0;
            p2.advance(t, 60, 110.0);
            p2.refresh();
            p2.stop();
            d_out = f_oss.str();
        }
        // (e) disabled progress: no output at all.
        std::string e_out;
        {
            std::ostringstream d_oss;
            rich::ConsoleOptions d_opts{.width = 60, .height = 25,
                                        .record = true, .legacy_windows = false};
            rich::Console d_console(d_oss, d_opts);
            rich::progress::Progress p3({}, false, 30.0, true);
            p3.set_console(&d_console);
            p3.start();
            p3.stop();
            e_out = d_oss.str();
            assert(e_out.empty());
        }
        // (f) wrap_file without a total throws.
        {
            bool threw = false;
            try {
                auto ss = std::make_shared<std::istringstream>(d5);
                auto buf = std::shared_ptr<std::streambuf>(ss, ss->rdbuf());
                auto r = prog.wrap_file(buf);
                (void)r;
            } catch (const std::invalid_argument&) {
                threw = true;
            }
            assert(threw);
        }
        // (g) transient progress on a non-dumb console: stop() erases the
        // frame region and restores the cursor (restore_cursor control —
        // gated by the dumb guard only, not is_terminal); (h) non-transient
        // control. TERM switched in-process (restored after).
        std::string g_out;
        std::string h_out;
        std::string i_out;
        std::string j_out;
        {
            const std::string saved_term =
                std::string(getenv("TERM") ? getenv("TERM") : "");
            set_env("TERM", "xterm-256color");
            {
                std::ostringstream g_oss;
                rich::ConsoleOptions g_opts{.width = 60, .height = 25,
                                            .record = false,
                                            .legacy_windows = false,
                                            .no_color = true};
                rich::Console g_console(g_oss, g_opts);
                auto clock3 = std::make_shared<double>(200.0);
                rich::progress::Progress p5({}, false, 30.0, false, true);
                p5.set_console(&g_console);
                p5.set_get_time([clock3] { return *clock3; });
                int t5 = p5.add_task("Reading", 100, 0, true, true, 200.0);
                p5.start();
                *clock3 = 210.0;
                p5.advance(t5, 50, 210.0);
                p5.stop();
                g_out = g_oss.str();
            }
            {
                std::ostringstream h_oss;
                rich::ConsoleOptions h_opts{.width = 60, .height = 25,
                                            .record = false,
                                            .legacy_windows = false,
                                            .no_color = true};
                rich::Console h_console(h_oss, h_opts);
                auto clock4 = std::make_shared<double>(200.0);
                rich::progress::Progress p6({}, false, 30.0, false, false);
                p6.set_console(&h_console);
                p6.set_get_time([clock4] { return *clock4; });
                int t6 = p6.add_task("Reading", 100, 0, true, true, 200.0);
                p6.start();
                *clock4 = 210.0;
                p6.advance(t6, 50, 210.0);
                p6.stop();
                h_out = h_oss.str();
            }
            // (i)/(j) same shapes on forced-terminal (interactive) consoles:
            // start hides the cursor and renders the initial frame; stop
            // re-renders in place via position_cursor, adds a blank line
            // (console.line), re-shows the cursor, and (i) transient
            // additionally restores the cursor.
            {
                std::ostringstream i_oss;
                rich::ConsoleOptions i_opts{.width = 60, .height = 25,
                                            .record = false,
                                            .legacy_windows = false,
                                            .no_color = true,
                                            .force_terminal = true};
                rich::Console i_console(i_oss, i_opts);
                auto clock5 = std::make_shared<double>(300.0);
                rich::progress::Progress p7({}, false, 30.0, false, true);
                p7.set_console(&i_console);
                p7.set_get_time([clock5] { return *clock5; });
                int t7 = p7.add_task("Reading", 100, 0, true, true, 300.0);
                p7.start();
                *clock5 = 310.0;
                p7.advance(t7, 50, 310.0);
                p7.stop();
                i_out = i_oss.str();
            }
            {
                std::ostringstream j_oss;
                rich::ConsoleOptions j_opts{.width = 60, .height = 25,
                                            .record = false,
                                            .legacy_windows = false,
                                            .no_color = true,
                                            .force_terminal = true};
                rich::Console j_console(j_oss, j_opts);
                auto clock6 = std::make_shared<double>(300.0);
                rich::progress::Progress p8({}, false, 30.0, false, false);
                p8.set_console(&j_console);
                p8.set_get_time([clock6] { return *clock6; });
                int t8 = p8.add_task("Reading", 100, 0, true, true, 300.0);
                p8.start();
                *clock6 = 310.0;
                p8.advance(t8, 50, 310.0);
                p8.stop();
                j_out = j_oss.str();
            }
            set_env("TERM", saved_term.c_str());
        }
        // (k) text-mode reader (mode "r"): TextIOWrapper newline conversion
        // (\r\n, \r, \n -> \n); the task advances with RAW bytes (11, not
        // the 10 converted chars). Surface: name, no mode (failure =
        // Python AttributeError), isatty/readable/seekable/writable,
        // fileno works. (l) binary reader surface (mode "rb"): name/mode/
        // fileno, isatty/readable/seekable/writable, tell/seek — the fd
        // value itself is not printed (environment-dependent).
        std::string out_kl;
        {
            auto py_repr = [](const std::string& s) {
                std::string r = "'";
                for (char ch : s) {
                    if (ch == '\n')
                        r += "\\n";
                    else if (ch == '\r')
                        r += "\\r";
                    else if (ch == '\'')
                        r += "\\'";
                    else
                        r.push_back(ch);
                }
                r += "'";
                return r;
            };
            const std::string data_t = "a\r\nb\rc\nd\re\n";
            const std::filesystem::path tmp2 = std::filesystem::temp_directory_path() /
                                               "richcpp_prog_text_oracle.txt";
            {
                std::ofstream of(tmp2, std::ios::binary);
                of << data_t;
            }
            auto rt = prog.open(tmp2.string(), "r");
            auto nm = rt.name();
            assert(nm == tmp2.string());
            bool no_mode = false;
            try {
                rt.mode();
            } catch (const std::ios_base::failure&) {
                no_mode = true;
            }
            assert(no_mode);
            assert(!rt.isatty() && rt.readable() && rt.seekable() &&
                   !rt.writable());
            auto fno = rt.fileno();
            assert(fno >= 0);
            auto line_t = rt.readline();
            auto chunk_t = rt.read(5);
            auto rest_t = rt.read();
            rt.close();
            assert(line_t == "a\n" && chunk_t == "b\nc\nd" &&
                   rest_t == "\ne\n");
            auto rb = prog.open(tmp2.string(), "rb");
            auto nm2 = rb.name();
            auto md = rb.mode();
            assert(nm2 == tmp2.string() && md == "rb");
            assert(!rb.isatty() && rb.readable() && rb.seekable() &&
                   !rb.writable());
            auto fno2 = rb.fileno();
            assert(fno2 >= 0);
            auto pos0 = rb.tell();
            auto rd = rb.read(3);
            (void)rd;
            auto pos1 = rb.tell();
            rb.seek(2);
            auto pos2 = rb.tell();
            rb.close();
            std::filesystem::remove(tmp2);
            p_console.print(rich::AnyRenderable(prog));
            out_kl = "k:" + py_repr(line_t) + "," + py_repr(chunk_t) +
                     "," + py_repr(rest_t) + ";l:" + std::to_string(pos0) +
                     "," + std::to_string(pos1) + "," + std::to_string(pos2);
        }
        // Python oracle: sink2 (recorded) + sink3 (raw, case d) +
        // sink4 (raw, case e) + sink5 (raw, case g) + sink6 (raw, case h)
        // + sink7 (raw, case i) + sink8 (raw, case j) + out_kl.
        std::cout << p_console.export_text() << d_out << e_out << g_out
                  << h_out << i_out << j_out << out_kl;
        return 0;
    } else if (test_name == "render_hooks") {
        // Console render hooks — mirrors the Python oracle: push/pop stack,
        // per-print snapshot, hooks applied in push order (replace,
        // duplicate, drop), pop restores previous behavior.
        std::ostringstream oss;
        rich::ConsoleOptions opts{.width = 60, .record = true,
                                  .legacy_windows = false, .no_color = true};
        rich::Console con(oss, opts);
        struct PrefixHook : rich::RenderHook {
            std::vector<rich::AnyRenderable> process_renderables(
                const std::vector<rich::AnyRenderable>& rs) override {
                std::vector<rich::AnyRenderable> out;
                out.reserve(rs.size() * 2);
                for (const auto& r : rs) {
                    out.push_back(
                        rich::AnyRenderable(rich::Text{std::string("A>"), {}}));
                    out.push_back(r);
                }
                return out;
            }
        };
        struct DupHook : rich::RenderHook {
            std::vector<rich::AnyRenderable> process_renderables(
                const std::vector<rich::AnyRenderable>& rs) override {
                std::vector<rich::AnyRenderable> out = rs;  // rs + rs
                out.insert(out.end(), rs.begin(), rs.end());
                return out;
            }
        };
        struct DropHook : rich::RenderHook {
            std::vector<rich::AnyRenderable> process_renderables(
                const std::vector<rich::AnyRenderable>&) override {
                return {};
            }
        };
        con.print("plain");
        con.push_render_hook(std::make_shared<PrefixHook>());
        con.print("hello");
        con.push_render_hook(std::make_shared<DupHook>());
        con.print("dup");
        con.pop_render_hook();
        con.print("again");
        con.pop_render_hook();
        con.print("final");
        con.push_render_hook(std::make_shared<DropHook>());
        con.print("invisible");
        con.pop_render_hook();
        con.print("end");

        // log() routes its row through the hook snapshot too (log_time/
        // log_path off — deterministic, no caller frame).
        rich::ConsoleOptions lopts{.width = 60, .record = true,
                                   .legacy_windows = false, .no_color = true};
        std::ostringstream log_oss;
        rich::Console lcon(log_oss, lopts);
        auto lo = [] {
            rich::LogOptions o;
            o.show_time = false;  // Python log_time=False
            return o;
        };
        lcon.log({std::string_view("hooked log")}, lo());
        lcon.push_render_hook(std::make_shared<PrefixHook>());
        lcon.log({std::string_view("prefixed log")}, lo());
        lcon.pop_render_hook();
        lcon.push_render_hook(std::make_shared<DropHook>());
        lcon.log({std::string_view("dropped log")}, lo());
        lcon.pop_render_hook();
        lcon.log({std::string_view("plain log")}, lo());
        std::cout << con.export_text() << log_oss.str();
        return 0;
    } else if (test_name == "env_size") {
        // COLUMNS/LINES env vars at construction (width/height = 0 = auto);
        // non-numeric values ignored. A non-dumb TERM is required: on a dumb
        // terminal Console.size short-circuits to 80x25 (Python).
        std::ostringstream oss;
        // std::string copies: the CRT environment buffers are reallocated by
        // set_env, so raw getenv() pointers would dangle by restore time.
        std::vector<std::pair<std::string, std::string>> saved;
        for (const char* k : {"COLUMNS", "LINES", "TERM"}) {
            if (const char* v = std::getenv(k)) saved.emplace_back(k, v);
        }
        set_env("TERM", "xterm-256color");
        set_env("COLUMNS", "42");
        set_env("LINES", "12");
        {
            rich::ConsoleOptions o{.width = 0, .record = true,
                                   .legacy_windows = false, .no_color = true};
            rich::Console c(oss, o);
            char buf[32];
            std::snprintf(buf, sizeof buf, "w=%zu h=%zu\n", c.width(), c.height());
            oss << buf;
            c.rule("w42");
        }
        set_env("COLUMNS", "12x");  // non-numeric: ignored -> 80
        set_env("LINES", "7");
        {
            rich::ConsoleOptions o{.width = 0, .height = 12, .record = true,
                                   .legacy_windows = false, .no_color = true};
            rich::Console c2(oss, o);
            char buf[32];
            std::snprintf(buf, sizeof buf, "h=%zu\n", c2.height());
            oss << buf;
            c2.rule("w80");
        }
        for (const auto& [k, v] : saved) set_env(k.c_str(), v.c_str());
        for (const char* k : {"COLUMNS", "LINES"}) unset_env(k);
        std::cout << oss.str();
        return 0;
    } else if (test_name == "no_color_env") {
        // NO_COLOR env vs the explicit no_color option (rich.console
        // L725-728): no_color = no_color if no_color is not None else
        // environ.get("NO_COLOR", "") != "" — an empty NO_COLOR keeps color
        // ON; an explicit option always wins. An explicit 256-color system
        // + force_terminal makes the SGR deterministic on any host.
        const std::string saved_nc(
            std::getenv("NO_COLOR") ? std::getenv("NO_COLOR") : "");
        const bool nc_set = std::getenv("NO_COLOR") != nullptr;
        auto emit = [](std::optional<bool> no_color) {
            rich::ConsoleOptions o{.width = 20, .record = false,
                                   .legacy_windows = false,
                                   .force_terminal = true,
                                   .color_system = rich::ColorSystem::EightBit,
                                   .no_color = no_color};
            std::ostringstream oss;
            rich::Console c(oss, o);
            c.print(std::string_view("[color(196)]a[/]"));
            return oss.str();
        };
        std::string out;
        set_env("NO_COLOR", "1");
        out += "a:" + emit(std::nullopt);  // env set -> plain
        unset_env("NO_COLOR");
        out += "b:" + emit(std::nullopt);  // env unset -> SGR
        set_env("NO_COLOR", "");
        out += "c:" + emit(std::nullopt);  // empty env -> SGR ("" != "" is False)
        out += "e:" + emit(false);         // explicit False wins
        unset_env("NO_COLOR");
        out += "d:" + emit(true);          // explicit True wins
        if (nc_set)
            set_env("NO_COLOR", saved_nc.c_str());
        else
            unset_env("NO_COLOR");
        std::cout << out;
        return 0;
    } else if (test_name == "console_live") {
        // Console-managed live API — mirrors the Python oracle:
        // set_window_title (terminal-gated), set_alt_screen/is_alt_screen
        // via screen(), update_screen/update_screen_lines (NoAltScreen
        // guard), set_live/clear_live stack.
        std::ostringstream oss;
        rich::ConsoleOptions opts{.width = 60, .record = true,
                                  .legacy_windows = false, .no_color = true};
        rich::Console con(oss, opts);
        // (a) set_window_title on a non-terminal console: false, no output.
        bool r_a = con.set_window_title("hello");
        assert(!r_a);
        // (b) update_screen / update_screen_lines outside alt screen throw
        //     runtime_error (Python NoAltScreen).
        bool threw = false;
        try {
            con.update_screen(rich::AnyRenderable(rich::Text{std::string("x"), {}}));
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
        threw = false;
        try {
            std::vector<std::vector<rich::Segment>> lines{{rich::Segment("x")}};
            con.update_screen_lines(lines);
        } catch (const std::runtime_error&) {
            threw = true;
        }
        assert(threw);
        // (c) forced terminal: set_window_title returns true (the dumb
        //     guard swallows the ESC]0;title BEL bytes).
        std::ostringstream oss2;
        rich::ConsoleOptions fopts{.width = 60, .record = true,
                                   .legacy_windows = false, .no_color = true,
                                   .force_terminal = true};
        rich::Console fcon(oss2, fopts);
        bool r_c = fcon.set_window_title("Rich");
        assert(r_c);
        // (d) screen() context: is_alt_screen toggles; update_screen writes
        //     a whole-screen ScreenUpdate at 0,0; update_screen_lines with an
        //     x/y offset.
        std::ostringstream oss3;
        rich::ConsoleOptions sopts{.width = 20, .height = 5, .record = true,
                                   .legacy_windows = false, .no_color = true,
                                   .force_terminal = true};
        rich::Console scon(oss3, sopts);
        bool r_d0 = scon.is_alt_screen();
        assert(!r_d0);
        {
            auto sc = scon.screen(true, std::string());
            bool r_d1 = scon.is_alt_screen();
            assert(r_d1);
            scon.update_screen(
                rich::AnyRenderable(rich::Text{std::string("hi"), {}}));
            // c3.options carries the height in size only (height field
            // unset) — no height fill, one line.
            auto lines = scon.render_lines(
                {rich::AnyRenderable(rich::Text{std::string("lo"), {}})},
                rich::Options{.width = 20}, nullptr, /*pad=*/true);
            scon.update_screen_lines(lines, 2, 1);
        }
        bool r_d2 = scon.is_alt_screen();
        assert(!r_d2);
        // (e) set_live / clear_live stack: first push is topmost, second is
        //     not; popping both.
        rich::live::Live live1(rich::AnyRenderable(rich::Text{std::string(""), {}}),
                               4.0, false, oss);
        bool r_e1 = con.set_live(live1);
        assert(r_e1);
        rich::live::Live live2(rich::AnyRenderable(rich::Text{std::string(""), {}}),
                               4.0, false, oss);
        bool r_e2 = con.set_live(live2);
        assert(!r_e2);
        con.clear_live();
        con.clear_live();
        std::cout << oss.str() << oss2.str() << oss3.str();
        return 0;
    } else if (test_name == "pager_basic") {
        // Console.pager context — mirrors the Python oracle: prints are
        // diverted from the stream (and not recorded) to the pager; the
        // custom Pager receives the rendered content at exit; the
        // styles/links flags (no-op for a no-color console).
        struct RecPager : rich::pager::Pager {
            std::vector<std::string> shown;
            void show(const std::string& content) override {
                shown.push_back(content);
            }
        };
        std::ostringstream oss;
        rich::ConsoleOptions opts{.width = 40, .record = true,
                                  .legacy_windows = false, .no_color = true};
        rich::Console con(oss, opts);
        RecPager p1;
        {
            auto ctx = con.pager(&p1);
            con.print("page one");
            con.print("page two");
        }
        RecPager p2;
        {
            auto ctx = con.pager(&p2, /*styles=*/true, /*links=*/true);
            con.print("kept");
        }
        // The stream receives nothing; each pager gets one show; nothing is
        // recorded while paged.
        assert(oss.str().empty());
        assert(p1.shown.size() == 1);
        assert(p2.shown.size() == 1);
        std::string rec = con.export_text();
        assert(rec.empty());
        std::cout << "A>" << p1.shown[0] << "B>" << p2.shown[0];
        return 0;
    } else if (test_name == "spinner_registry") {
        // Spinner registry: frame selection math, ctor speed, attached text,
        // deferred speed update, custom frames/interval — mirrors the Python
        // oracle (Spinner.render exercised directly).
        std::ostringstream t_oss;
        auto show = [&](rich::status::Spinner& sp, double t) {
            t_oss << sp.render(t) << "\n";
        };

        rich::status::Spinner sp("dots");
        sp.render(0.0);
        show(sp, 0.24);
        sp = rich::status::Spinner("line");
        sp.render(0.0);
        show(sp, 0.39);
        sp = rich::status::Spinner("dots12");
        sp.render(0.0);
        show(sp, 0.80);
        sp = rich::status::Spinner("weather");
        sp.render(0.0);
        show(sp, 0.75);
        sp = rich::status::Spinner("material");
        sp.render(0.0);
        show(sp, 1.68);
        sp = rich::status::Spinner("point");
        sp.render(0.0);
        show(sp, 0.20);

        sp = rich::status::Spinner("dots", std::string(), std::string(), 2.0);
        sp.render(0.0);
        show(sp, 0.24);

        sp = rich::status::Spinner("line", "loading...");
        sp.render(0.0);
        show(sp, 0.26);

        sp = rich::status::Spinner("dots");
        sp.render(0.0);
        sp.set_speed(4.0);
        show(sp, 0.08);
        show(sp, 0.16);

        sp = rich::status::Spinner("dots");
        sp.set_frames({{"a"}, {"b"}, {"c"}}, 100.0);
        sp.render(0.0);
        show(sp, 0.1);
        show(sp, 0.2);

        std::cout << t_oss.str();
        return 0;
    } else if (test_name == "live_extras") {
        // Live extras: non-TTY final frame (no trailing newline), transient /
        // screen suppression, vertical overflow (crop/ellipsis/visible) via the
        // LiveRender-equivalent static helper. Mirrors oracle_gen live_extras.
        std::ostringstream out;

        auto text = [](const std::string& s) {
            return rich::AnyRenderable(rich::Text{s, {}});
        };

        // (a) basic final frame
        {
            rich::live::Live live(text("hello"), 4.0, false, out, 60);
            live.start();
            live.stop();
        }
        std::cout << out.str();
        out.str("");
        std::cout << '\n';

        // (b) update then stop
        {
            rich::live::Live live(text("one"), 4.0, false, out, 60);
            live.update_renderable(text("two"));
            live.start();
            live.stop();
        }
        std::cout << out.str();
        out.str("");
        std::cout << '\n';

        // (c) transient -> nothing
        {
            rich::live::Live live(text("gone"), 4.0, true, out, 60);
            live.start();
            live.stop();
        }
        std::cout << out.str();
        out.str("");
        std::cout << '\n';

        // (d) screen -> transient forced -> nothing
        {
            rich::live::Live live(text("screen"), 4.0, false, out, 60, true, "ellipsis");
            live.start();
            live.stop();
        }
        std::cout << out.str();
        out.str("");
        std::cout << '\n';

        // (e) vertical overflow (height 25, width 60)
        auto big = [] {
            std::vector<std::vector<rich::Segment>> lines;
            for (int i = 0; i < 30; ++i) {
                char buf[8];
                std::snprintf(buf, sizeof buf, "L%02d", i);
                lines.push_back({{std::string(buf), {}}});
            }
            return lines;
        };
        auto emit = [](std::vector<std::vector<rich::Segment>> lines) {
            for (size_t i = 0; i < lines.size(); ++i) {
                for (const auto& s : lines[i]) std::cout << s.text;
                if (i + 1 < lines.size()) std::cout << '\n';
            }
        };
        emit(rich::live::Live::apply_vertical_overflow(big(), 25, "crop", 60));
        std::cout << '\n';
        emit(rich::live::Live::apply_vertical_overflow(big(), 25, "ellipsis", 60));
        std::cout << '\n';
        emit(rich::live::Live::apply_vertical_overflow(big(), 25, "visible", 60));
        std::cout << '\n';
        emit(rich::live::Live::apply_vertical_overflow(
            std::vector<std::vector<rich::Segment>>{{{std::string("short"), {}}}},
            25, "crop", 60));
        std::cout << '\n';

        // (f) get_renderable equivalent: fresh renderable per live instance
        {
            rich::live::Live l1(text("first"), 4.0, false, out, 60);
            l1.start();
            l1.stop();
            rich::live::Live l2(text("second"), 4.0, false, out, 60);
            l2.start();
            l2.stop();
        }
        std::cout << out.str();
        std::cout << '\n';
        return 0;
    } else if (test_name == "pretty_sgr") {
        // Raw SGR: Pretty's ReprHighlighter coloring (repr.brace/number/str/
        // bool/none/ellipsis + repr.indent guides) — mirrors oracle_gen.
        rich::ConsoleOptions p_opts{.width = 60, .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false, .legacy_windows = false};
        std::ostringstream p_oss;
        rich::Console pc(p_oss, p_opts);
        pc.print(rich::pretty::pretty(std::make_tuple(1, std::string("two"), true,
                                                           std::nullptr_t{})));
        pc.print(rich::pretty::pretty(std::map<std::string, int>{{"a", 1}, {"b", 2}}));
        std::vector<int> pv;
        for (int i = 12; i < 27; ++i) pv.push_back(i);
        pc.print(rich::pretty::pretty(pv));
        {
            rich::pretty::PrettyOptions po;
            po.max_length = 3;
            pc.print(rich::pretty::pretty(std::vector<int>{1, 2, 3, 4, 5, 6}, po));
        }
        {
            rich::pretty::PrettyOptions po;
            po.indent_guides = true;
            pc.print(rich::pretty::pretty(std::vector<std::tuple<std::string, int>>{
                                                     {std::string(8, 'a'), 1},
                                                     {std::string(8, 'b'), 2}},
                                          po));
        }
        pc.print(rich::pretty::pretty(
            std::make_tuple(0.25, -2.5e3, std::string("end"))));
        {
            rich::pretty::PrettyOptions po;
            po.expand_all = true;
            pc.print(rich::pretty::pretty(std::map<std::string, std::map<std::string, std::vector<std::optional<double>>>>{
                {"k", {{"deep", {0.25, std::nullopt}}}}},
                                         po));
        }
        std::cout << p_oss.str();
        return 0;
    } else if (test_name == "syntax_extras") {
        // Raw SGR: pygments engine + generated themes (truecolor), mirroring
        // oracle_gen.syntax_extras.
        rich::ConsoleOptions s_opts{.width = 60, .force_terminal = true,
                                    .color_system = rich::ColorSystem::Truecolor,
                                    .no_color = false, .legacy_windows = false};
        std::ostringstream s_oss;
        rich::Console sc(s_oss, s_opts);
        const std::string py = "def f(x):\n    \"\"\"doc.\"\"\"\n    return x + 1\n";
        sc.print(rich::highlight::syntax(py, "python"));
        sc.print(rich::highlight::syntax(
            "const x = 42;\n// c\nconsole.log(x);\n", "javascript"));
        sc.print(rich::highlight::syntax(
            "{\"a\": [1, 2.5, true, null], \"b\": \"s\"}\n", "json"));
        sc.print(rich::highlight::syntax("#!/bin/bash\necho hi\nexport P=1\n",
                                         "bash"));
        sc.print(rich::highlight::syntax("SELECT id, name FROM t WHERE id = 5;\n",
                                         "sql"));
        sc.print(rich::highlight::syntax("func main() {\n\tfmt.Println(1)\n}\n",
                                         "go"));
        sc.print(rich::highlight::syntax("fn main() {\n    let x = 1;\n}\n",
                                         "rust"));
        sc.print(rich::highlight::syntax("-- c\nlocal x = 1\nprint(x)\n", "lua"));
        sc.print(rich::highlight::syntax(
            "cmake_minimum_required(VERSION 3.0)\nadd_executable(a m.c)\n",
            "cmake"));
        sc.print(rich::highlight::syntax("# T\n\nsome **b**\n", "markdown"));
        sc.print(rich::highlight::syntax("[sec]\nkey = value\n", "ini"));
        sc.print(rich::highlight::syntax("# t\n[table]\nx = 1\n", "toml"));
        sc.print(rich::highlight::syntax("\\section{T}\nSome $x^2$ math.\n",
                                         "tex"));
        for (const char* theme : {"monokai", "dracula", "solarized-dark",
                                  "github-dark", "nord", "tango"}) {
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", theme, {}}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.line_numbers = true;
            so.start_line = 10;
            so.highlight_lines = {12};
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.word_wrap = true;
            sc.print(rich::AnyRenderable(rich::highlight::Syntax{
                "int main() { return very_long_line_value + another + third;\n}\n",
                "cpp", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.tab_size = 8;
            sc.print(rich::AnyRenderable(rich::highlight::Syntax{
                "func main() {\n\tfmt.Println(1)\n}\n", "go", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.line_range_start = 2;
            so.line_range_end = 4;
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.code_width = 30;
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.indent_guides = true;
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", "monokai", so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.dedent = true;
            sc.print(rich::AnyRenderable(rich::highlight::Syntax{
                "    a = 1\n    b = 2\n\n    c = 3\n", "python", "monokai",
                so}));
        }
        {
            rich::highlight::SyntaxOptions so{};
            so.background_color = rich::Color::rgb(0x1e, 0x2e, 0x3e);
            sc.print(rich::AnyRenderable(
                rich::highlight::Syntax{py, "python", "monokai", so}));
        }
        sc.print(rich::highlight::syntax("hello world\n", "nosuchlexer"));
        std::cout << s_oss.str();
        return 0;
    } else if (test_name == "number_extras") {
        // rich::filesize — decimal (SI), binary (IEC, same _to_str semantics
        // as rich.filesize._to_str), pick_unit_and_suffix. Plain text lines,
        // mirroring oracle_gen.number_extras.
        const int64_t sizes[] = {0, 1, 2, 999, 1000, 1024, 9999, 10000,
                                 123456, 30000, 999999999, 1000000000,
                                 1123456789, 1000000000000LL,
                                 1000000000000000LL, 1000000000000000000LL,
                                 1000000000000123456LL, 2560000, 750000000,
                                 123456789012345LL, 9223372036854775807LL};
        for (auto s : sizes) std::cout << rich::filesize::decimal(s) << "\n";
        const int64_t pv[] = {30000, 1234567, 12345678901, 999999999999999999,
                              9223372036854775807LL};
        for (auto s : pv) {
            std::cout << rich::filesize::decimal(s, 0) << "\n";
            std::cout << rich::filesize::decimal(s, 2, "") << "\n";
            std::cout << rich::filesize::decimal(s, 3, "  ") << "\n";
        }
        const int64_t bv[] = {0, 1, 2, 1023, 1024, 1536, 1048576, 1234567890,
                              999999999999999999, 9223372036854775807LL};
        for (auto s : bv) std::cout << rich::filesize::binary(s) << "\n";
        std::cout << rich::filesize::binary(1234567, 2, "") << "\n";
        std::cout << rich::filesize::binary(999999999999999999, 0) << "\n";
        std::vector<std::string> suf = {"", "kB", "MB", "GB", "TB", "PB", "EB"};
        const int64_t picks[] = {0, 1, 999, 1000, 1001, 1000000, 1000005,
                                 1000000000, 1000000000001LL, 1000000000000000000LL};
        for (auto s : picks) {
            auto [u, x] = rich::filesize::pick_unit_and_suffix(s, suf, 1000);
            std::cout << std::to_string(static_cast<int64_t>(u)) << " " << x
                      << "\n";
        }
        return 0;
    } else if (test_name == "markup_escape") {
        // rich.markup.escape — plain text lines, mirrors oracle_gen.
        const char* samples[] = {"[bold]text[/]", "a [b] c",
                                 "nested [x] [y] z]", "[]", "[]]", "[/]",
                                 "\\[already", "no brackets", "[a/b/c]",
                                 "mix [ok] [bad] and [x]", "[ABC]", "[#tag]",
                                 "[@x]", "[123]", "a*[b] c", "**[x]",
                                 "[/x] y[/z]", "\\[/]", "\\\\[/]", "[a[b]",
                                 "[ab]cd]", "end\\"};
        for (const char* s : samples) std::cout << rich::markup_escape(s) << "\n";
        return 0;
    } else if (test_name == "prompt_basic") {
        // rich.prompt family — the harness pipes scripted stdin lines
        // (verify_oracle.py STDIN_SCRIPTS), same order as the Python oracle.
        using namespace rich::prompt;
        {
            Options o;
            o.choices = {"apple", "orange", "pear"};
            const std::string fruit = Prompt::ask(console, "Pick a fruit", o);
            console.print(std::string("fruit=") + fruit);
        }
        {
            const std::string user =
                Prompt::ask(console, "User", {}, std::string("anon"));
            console.print(std::string("user=") + user);
        }
        {
            Options o;
            o.choices = {"a", "b"};
            o.show_choices = false;
            const std::string nick = Prompt::ask(console, "Nick", o);
            console.print(std::string("nick=") + nick);
        }
        {
            const long long age = IntPrompt::ask(console, "Age");
            console.print(std::string("age=") + std::to_string(age));
        }
        {
            const long long count = IntPrompt::ask(console, "Count", {}, 5LL);
            console.print(std::string("count=") + std::to_string(count));
        }
        {
            const double temp = FloatPrompt::ask(console, "Temp", {}, 0.1);
            console.print(std::string("temp=") +
                          rich::prompt::detail::float_repr(temp));
        }
        {
            const double pi = FloatPrompt::ask(console, "Pi");
            console.print(std::string("pi=") +
                          rich::prompt::detail::float_repr(pi));
        }
        {
            const bool cont = Confirm::ask(console, "Continue?", {}, true);
            console.print(std::string("cont=") + (cont ? "True" : "False"));
        }
        {
            const bool del = Confirm::ask(console, "Delete?");
            console.print(std::string("del=") + (del ? "True" : "False"));
        }
        {
            const bool again = Confirm::ask(console, "Again?");
            console.print(std::string("again=") + (again ? "True" : "False"));
        }
        {
            Options o;
            o.choices = {"Border Terrier", "Collie"};
            o.case_sensitive = false;
            const std::string dog = Prompt::ask(console, "Dog", o);
            console.print(std::string("dog=") + dog);
        }
        {
            Options o;
            o.password = true;
            const std::string secret = Prompt::ask(console, "Secret", o);
            console.print(std::string("secret=") + secret);
        }
    } else if (test_name == "group_basic") {
        // rich.console.Group — a vertical stack of renderables, each
        // rendered with the console options; fit only changes measurement.
        // Python Table() defaults to box.HEAVY_HEAD; pin it explicitly
        // (the C++ default stays ROUNDED by design, see table_extras).
        rich::table::Table tbl(
            rich::table::TableOptions{.box = rich::box::HEAVY_HEAD});
        tbl.add_column("H1").add_column("H2").add_row({"x", "y"});
        std::vector<rich::AnyRenderable> kids;
        kids.push_back(rich::AnyRenderable(
            rich::StyledText{"[red]alpha[/red] beta gamma"}));
        kids.push_back(rich::AnyRenderable(
            rich::panel::Panel(rich::AnyRenderable(rich::Text{"boxed content", {}}),
                               {.title = "Box", .width = 20})));
        kids.push_back(rich::AnyRenderable(tbl));
        console.print(rich::AnyRenderable(rich::Group{std::move(kids)}));
        // fit only affects measurement, not rendering.
        std::vector<rich::AnyRenderable> short_kids;
        short_kids.push_back(rich::AnyRenderable(rich::Text{"short one", {}}));
        short_kids.push_back(rich::AnyRenderable(rich::Text{"short two", {}}));
        console.print(rich::AnyRenderable(rich::Group{std::move(short_kids), false}));
        // The measurement difference is observable through Columns: the
        // fit=False group measures the full available width, so it takes
        // its own row.
        auto group_of = [](std::string a, std::string b, bool fit) {
            std::vector<rich::AnyRenderable> g;
            g.push_back(rich::AnyRenderable(rich::Text{std::move(a), {}}));
            g.push_back(rich::AnyRenderable(rich::Text{std::move(b), {}}));
            return rich::AnyRenderable(rich::Group{std::move(g), fit});
        };
        std::vector<rich::AnyRenderable> cols;
        cols.push_back(group_of("pack one", "pack two", true));
        cols.push_back(group_of("row two", "row three", true));
        cols.push_back(group_of("wide one", "wide two", false));
        console.print(
            rich::decorator::columns(std::move(cols), /*spacing=*/2, /*max_columns=*/0));
    } else if (test_name == "console_extras") {
        // Mirror of oracle_gen.py console_extras: the Console convenience
        // extras (print_json, line, out, status, save_text) + Styled + the
        // top-level rich::print API. The global-console part writes to
        // std::cout BEFORE the rest of the output (same byte order as the
        // Python side).
        std::ostringstream oss;
        rich::ConsoleOptions o{.width = 60, .record = true,
                               .legacy_windows = false, .no_color = true};
        rich::Console c(oss, o);
        c.print_json("{\"a\": 1, \"b\": [true, null, \"x\"], \"c\": {\"d\": \"e\"}}");
        c.line(2);
        c.out(std::string("[bold]literal[/bold] ") + std::string(70, 'z'));
        c.out("a", "b");
        {
            auto st = c.status("working");
            c.print("inside status");
        }
        const std::string tmp = "richcpp_console_extras.txt";
        c.save_text(tmp);
        std::ifstream fin(tmp, std::ios::binary);
        std::ostringstream saved_oss;
        saved_oss << fin.rdbuf();
        std::remove(tmp.c_str());
        const std::string saved = saved_oss.str();
        const bool cleared = c.export_text().empty();
        rich::ConsoleOptions o2{.width = 60, .force_terminal = true,
                                .color_system = rich::ColorSystem::EightBit,
                                .no_color = false, .legacy_windows = false};
        std::ostringstream oss2;
        rich::Console c2(oss2, o2);
        c2.print(rich::AnyRenderable(
            rich::Styled{rich::AnyRenderable(rich::StyledText{"hello"}), "red"}));
        c2.print(rich::AnyRenderable(
            rich::Styled{rich::AnyRenderable(rich::StyledText{"a\nb"}), "red"}));
        c2.print(rich::AnyRenderable(
            rich::Styled{rich::AnyRenderable(rich::StyledText{"[bold]a[/]b"}), "red"}));
        rich::reconfigure(
            rich::ConsoleOptions{.width = 40, .no_color = true,
                                 .legacy_windows = false});
        // Capture the global console's bytes (plain text: no_color +
        // non-TTY) so they land on std::cout with the same byte semantics
        // as the Python side (whose stdout is newline-reconfigured below
        // to skip the platform \n -> \r\n translation).
        std::string global;
        {
            rich::Capture cap(rich::get_console());
            rich::print("global console", "multi arg");
            rich::print(std::string("wrap test ") + std::string(33, 'w'));
            rich::print_json("{\"k\": [1, 2]}");
            global = cap.get();
        }
        std::cout << global << oss.str() << "S" << oss2.str()
                  << "cleared=" << (cleared ? "True" : "False")
                  << " saved_len=" << saved.size();
        return 0;
    } else if (test_name == "align_extras") {
        // Mirror of oracle_gen.py align_extras: Align style/vertical/height/
        // pad/width + VerticalCenter, raw SGR on a forced 256-color terminal
        // (explicit height 25 so the console-height fallback matches Python).
        std::ostringstream oss;
        rich::ConsoleOptions o{.width = 20, .height = 25, .force_terminal = true,
                               .color_system = rich::ColorSystem::EightBit,
                               .no_color = false, .legacy_windows = false};
        rich::Console c(oss, o);
        auto st = [](const std::string& s) {
            return rich::AnyRenderable(rich::StyledText{std::move(s)});
        };
        c.print(rich::AnyRenderable(rich::align::Align(
            st("hello"), rich::align::Justify::Left, "red")));
        c.print(rich::AnyRenderable(rich::align::Align(
            rich::AnyRenderable(rich::Text{std::string("a\nb"), rich::parse_style_def("bold")}),
            rich::align::Justify::Center, "red")));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("hi"), rich::align::Justify::Center, "", rich::align::VAlign::None, false)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("x"), rich::align::Justify::Left, "", rich::align::VAlign::Top, true, 0, 3)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("x"), rich::align::Justify::Left, "", rich::align::VAlign::Middle, true, 0, 3)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("x"), rich::align::Justify::Left, "", rich::align::VAlign::Middle, true, 0, 4)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("x"), rich::align::Justify::Left, "", rich::align::VAlign::Top, true, 10, 4)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("y"), rich::align::Justify::Left, "", rich::align::VAlign::Bottom, true, 0, 3)));
        c.print(rich::AnyRenderable(rich::align::Align(
            st("z"), rich::align::Justify::Right, "cyan")));
        c.print(rich::AnyRenderable(rich::align::VerticalCenter{
            st("mid"), "yellow"}));
        std::cout << oss.str();
        return 0;
    } else if (test_name == "emoji_renderable") {
        // Mirror of oracle_gen.py emoji_renderable: Emoji renderable glyph /
        // variant selectors / style SGR + the NoEmoji exception message
        // (via out(): no markup, no auto-highlight, plain on both sides).
        std::ostringstream oss;
        rich::ConsoleOptions o{.width = 20, .height = 25, .force_terminal = true,
                               .color_system = rich::ColorSystem::EightBit,
                               .no_color = false, .legacy_windows = false};
        rich::Console c(oss, o);
        c.print(rich::AnyRenderable(rich::emoji::Emoji{std::string("smile")}));
        c.print(rich::AnyRenderable(rich::emoji::Emoji{std::string("smile"), "bold"}));
        c.print(rich::AnyRenderable(
            rich::emoji::Emoji{std::string("smile"), "bold", "text"}));
        c.print(rich::AnyRenderable(
            rich::emoji::Emoji{std::string("smile"), "none", "emoji"}));
        c.print(rich::AnyRenderable(rich::emoji::Emoji{std::string("rotating_light")}));
        try {
            (void)rich::emoji::Emoji{std::string("nope")};
            c.out("no-error");
        } catch (const rich::emoji::NoEmoji& e) {
            c.out(std::string("err:") + e.what());
        }
        std::cout << oss.str();
        return 0;
    } else if (test_name == "scope_log") {
        // Mirror of oracle_gen.py scope_log: render_scope panel (dunder-last
        // sort, key styles, pretty values) + Console.log with
        // LogOptions.locals (Python log(log_locals=True) — the scope is
        // appended in the message column). Python's caller-frame locals
        // include the closed-over console (c4), whose repr is
        // "<console width=60 None>" — passed as plain text here.
        std::ostringstream oss;
        rich::ConsoleOptions o{.width = 40, .legacy_windows = false};
        rich::Console c(oss, o);
        c.print(rich::render_scope({
            {"b", rich::pretty::pretty(2)},
            {"a", rich::pretty::pretty(std::string("x"))},
            {"__dunder__", rich::pretty::pretty(1)},
        }, std::string("[i]locals")));
        c.print(rich::render_scope({
            {"key with space", rich::pretty::pretty(std::vector<int>{1, 2, 3})},
            {"z", rich::AnyRenderable(rich::StyledText{"None"})},
        }));
        std::ostringstream l_oss;
        rich::ConsoleOptions lo{.width = 60, .legacy_windows = false};
        rich::Console lc(l_oss, lo);
        std::tm t{};
        t.tm_year = 2026 - 1900; t.tm_mon = 6; t.tm_mday = 22;
        t.tm_hour = 21; t.tm_min = 53; t.tm_sec = 33;
        auto lopts = [&]() {
            rich::LogOptions o2;
            o2.time = t;
            o2.show_path = false;
            return o2;
        };
        {
            auto o2 = lopts();
            o2.locals = rich::render_scope({
                {"alpha", rich::pretty::pretty(1)},
                {"beta", rich::pretty::pretty(std::string("abc"))},
                {"c4", rich::AnyRenderable(rich::StyledText{std::string("<console width=60 None>")})},
            }, std::string("[i]locals"));
            lc.log({std::string_view("hello world")}, o2);
        }
        {
            auto o2 = lopts();
            o2.locals = rich::render_scope({
                {"c4", rich::AnyRenderable(rich::StyledText{std::string("<console width=60 None>")})},
                {"gamma", rich::pretty::pretty(std::map<std::string, std::string>{{"k", "v"}})},
            }, std::string("[i]locals"));
            lc.log({std::string_view("again")}, o2);
        }
        std::cout << oss.str() << "L" << l_oss.str();
        return 0;
    } else if (test_name == "print_opts") {
        // Mirror of oracle_gen.py print_opts: rich::print with explicit
        // sep/end on the global console (width 40, no_color, non-TTY) — the
        // captured bytes land on stdout before the "P" marker, like the
        // Python side.
        rich::reconfigure(rich::ConsoleOptions{
            .width = 40, .no_color = true, .legacy_windows = false});
        std::string global;
        {
            rich::Capture cap(rich::get_console());
            rich::print(rich::PrintOpts{.sep = "-", .end = "!"}, "a", "b");
            rich::print(rich::PrintOpts{.sep = "", .end = ""}, "x", "y");
            rich::print(rich::PrintOpts{.sep = " ", .end = ""}, "p", "q");
            rich::print();
            rich::print(rich::PrintOpts{.sep = " ", .end = "?"}, "solo");
            global = cap.get();
        }
        std::cout << global << "P";
        return 0;
    } else if (test_name == "live_tty") {
        // Mirror of oracle_gen.py live_tty: Live real-TTY bytes with
        // auto_refresh=false (start renders one frame; stop renders the
        // final visible-overflow frame) + force_interactive. Internal
        // console: width 20, height 5, forced 256-color, no_color off.
        auto make_console_opts = [] {
            rich::ConsoleOptions co;
            co.color_system = rich::ColorSystem::EightBit;
            co.force_terminal = true;
            co.no_color = false;
            return co;
        };
        auto plain = [](const std::string& s) {
            return rich::AnyRenderable(rich::Text{std::move(s), {}});
        };
        const size_t height = 5;
        std::string out;
        // (1) basic: hello -> world (update refresh=true)
        {
            std::ostringstream oss;
            rich::live::Live live(plain("hello"), 100.0, false, oss, 20, false,
                                  "ellipsis", false, true, height, make_console_opts());
            live.start();
            live.update_renderable(plain("world"), true);
            live.stop();
            out += oss.str();
        }
        out += "|";
        // (2) transient: restore_cursor on stop
        {
            std::ostringstream oss;
            rich::live::Live live(plain("hello"), 100.0, true, oss, 20, false,
                                  "ellipsis", false, true, height, make_console_opts());
            live.start();
            live.stop();
            out += oss.str();
        }
        out += "|";
        // (3) screen: alt screen enter/leave, padded 20x5 frames
        {
            std::ostringstream oss;
            rich::live::Live live(plain("hello"), 100.0, false, oss, 20, true,
                                  "ellipsis", false, true, height, make_console_opts());
            live.start();
            live.update_renderable(plain("world"), true);
            live.stop();
            out += oss.str();
        }
        out += "|";
        const std::string big = "L0\nL1\nL2\nL3\nL4\nL5\nL6\nL7";
        // (4) crop overflow at height 5
        {
            std::ostringstream oss;
            rich::live::Live live(plain(big), 100.0, false, oss, 20, false,
                                  "crop", false, true, height, make_console_opts());
            live.start();
            live.stop();
            out += oss.str();
        }
        out += "|";
        // (5) ellipsis overflow (live.ellipsis SGR on the "..." line)
        {
            std::ostringstream oss;
            rich::live::Live live(plain(big), 100.0, false, oss, 20, false,
                                  "ellipsis", false, true, height, make_console_opts());
            live.start();
            live.stop();
            out += oss.str();
        }
        std::cout << out;
        return 0;
    } else if (test_name == "parity_extras") {
        // Gap-parity batch — mirrors the Python oracle:
        // Bar renders, box substitution (legacy/ascii), ANSI syntax themes,
        // named exception messages, cells split_text/set_cell_size,
        // ColorSystem.WINDOWS downgrade, markup base style + emoji variant.
        std::string out;
        // (1) Bar renders (no_color: block glyphs only)
        {
            std::ostringstream oss;
            rich::ConsoleOptions bopts{.width = 40, .record = true,
                                       .legacy_windows = false,
                                       .no_color = true};
            rich::Console con(oss, bopts);
            con.print(rich::AnyRenderable(rich::Bar(10.0, 3.0, 7.0, 20)));
            con.print(rich::AnyRenderable(rich::Bar(4.0, 1.0, 3.0, 17)));
            con.print(rich::AnyRenderable(rich::Bar(10.0, 9.0, 2.0, 12)));
            con.print(rich::AnyRenderable(
                rich::Bar(10.0, 2.0, 8.0, 20, "red", "blue")));
            out += oss.str();
        }
        out += "===\n";
        // (2) Bar color parse error message
        {
            try {
                rich::Bar b(10.0, 0.0, 5.0, std::nullopt, "notacolor",
                            "default");
                (void)b;
                out += "NO-THROW\n";
            } catch (const rich::ColorParseError& e) {
                out += e.what();
                out += "\n";
            }
        }
        // (3) box substitution: legacy windows + ascii_only consoles
        {
            std::ostringstream oss2;
            rich::ConsoleOptions lopts{.width = 30, .height = 25,
                                       .record = true,
                                       .legacy_windows = true,
                                       .force_terminal = true};
            rich::Console lcon(oss2, lopts);
            lcon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("rounded"), {}}),
                {.title = "L", .width = 16, .box = rich::box::ROUNDED})));
            lcon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("heavy"), {}}),
                {.width = 16, .box = rich::box::HEAVY_HEAD})));
            lcon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("sh"), {}}),
                {.width = 16, .box = rich::box::SIMPLE_HEAVY})));
            lcon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("mh"), {}}),
                {.width = 16, .box = rich::box::MINIMAL_HEAVY_HEAD})));
            rich::ConsoleOptions aopts{.width = 30, .height = 25,
                                       .record = true, .ascii_only = true,
                                       .force_terminal = true};
            rich::Console acon(oss2, aopts);
            acon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("heavy2"), {}}),
                {.width = 16, .box = rich::box::HEAVY})));
            acon.print(rich::AnyRenderable(rich::panel::Panel(
                rich::AnyRenderable(rich::Text{std::string("ascii keeps"), {}}),
                {.width = 16, .box = rich::box::ASCII})));
            rich::table::Table t3{rich::table::TableOptions{
                .box = rich::box::HEAVY_HEAD, .width = 16}};
            t3.add_column("A", rich::table::Justify::Left);
            t3.add_row({"1"});
            acon.print(rich::AnyRenderable(t3));
            out += oss2.str();
        }
        out += "===\n";
        // (4) ANSI dark syntax theme (no background)
        {
            std::ostringstream oss3;
            rich::ConsoleOptions sopts{.width = 40, .record = true,
                                       .legacy_windows = false,
                                       .no_color = true};
            rich::Console scon(oss3, sopts);
            scon.print(rich::AnyRenderable(
                rich::highlight::Syntax{"def f(x):\n    return x + 1",
                                        "python", "ansi_dark", {}}));
            out += oss3.str();
        }
        out += "===\n";
        // (5) named exception messages
        {
            std::ostringstream msg;
            try {
                rich::parse_markup(std::string_view("[/x]"));
                msg << "NO-THROW\n";
            } catch (const rich::MarkupError& e) {
                msg << e.what() << "\n";
            }
            out += msg.str();
            msg.str("");
            msg.clear();
            try {
                rich::parse_markup(std::string_view("[red]hi[/green]"));
                msg << "NO-THROW\n";
            } catch (const rich::MarkupError& e) {
                msg << e.what() << "\n";
            }
            out += msg.str();
            msg.str("");
            msg.clear();
            try {
                rich::parse_markup(std::string_view("[/]"));
                msg << "NO-THROW\n";
            } catch (const rich::MarkupError& e) {
                msg << e.what() << "\n";
            }
            out += msg.str();
            msg.str("");
            msg.clear();
            try {
                rich::Style s = rich::parse_style_def("on");
                (void)s;
                msg << "NO-THROW\n";
            } catch (const rich::StyleSyntaxError& e) {
                msg << e.what() << "\n";
            }
            out += msg.str();
            msg.str("");
            msg.clear();
            try {
                rich::Style s = rich::parse_style_def("on nopecolor");
                (void)s;
                msg << "NO-THROW\n";
            } catch (const rich::StyleSyntaxError& e) {
                msg << e.what() << "\n";
            }
            out += msg.str();
            msg.str("");
            msg.clear();
            {
                std::ostringstream oss4;
                rich::ConsoleOptions sopts{.width = 40, .record = true,
                                           .legacy_windows = false,
                                           .no_color = true};
                rich::Console scon(oss4, sopts);
                try {
                    rich::Style s = scon.get_style("nope_style_name", "");
                    (void)s;
                    msg << "NO-THROW\n";
                } catch (const rich::MissingStyle& e) {
                    msg << e.what() << "\n";
                }
                out += msg.str();
                msg.str("");
                msg.clear();
                try {
                    scon.update_screen(
                        rich::AnyRenderable(rich::Text{std::string("x"), {}}));
                    msg << "NO-THROW\n";
                } catch (const rich::NoAltScreen& e) {
                    msg << e.what() << "\n";
                }
                out += msg.str();
            }
        }
        out += "===\n";
        // (6) cells functions on CJK/emoji
        {
            // Python repr of an ASCII string: single quotes, \ and ' escaped.
            auto qstr = [](std::string_view s) {
                std::string r;
                r += "'";
                for (char c : s) {
                    if (c == '\'') r += "\\'";
                    else if (c == '\\') r += "\\\\";
                    else r += c;
                }
                r += "'";
                return r;
            };
            out += qstr(rich::unicode::set_cell_size("a中b", 3));
            out += "\n";
            out += qstr(rich::unicode::set_cell_size("a中b", 2));
            out += "\n";
            auto p1 = rich::unicode::split_text("a中b", 1);
            out += qstr(p1.first) + "|" + qstr(p1.second) + "\n";
            auto p2 = rich::unicode::split_text("a中b", 2);
            out += qstr(p2.first) + "|" + qstr(p2.second) + "\n";
            auto p3 = rich::unicode::split_text("abcde", 2);
            out += qstr(p3.first) + "|" + qstr(p3.second) + "\n";
            auto p4 = rich::unicode::split_text("😀a", 1);
            out += qstr(p4.first) + "|" + qstr(p4.second) + "\n";
            out += qstr(rich::unicode::set_cell_size("😀a", 2));
            out += "\n";
        }
        out += "===\n";
        // (7) WINDOWS color system: downgrade + SGR
        {
            std::ostringstream oss5;
            rich::ConsoleOptions wopts{.width = 20, .record = true,
                                       .force_terminal = true,
                                       .color_system =
                                           rich::ColorSystem::Windows};
            rich::Console wcon(oss5, wopts);
            wcon.print(rich::AnyRenderable(rich::Text{
                std::string("x"), rich::parse_style_def("rgb(204,51,0)")}));
            wcon.print(rich::AnyRenderable(rich::Text{
                std::string("y"), rich::parse_style_def("on #00ff00")}));
            out += oss5.str();
        }
        out += "===\n";
        // (8) markup base style + emoji default variant
        {
            std::ostringstream oss6;
            rich::ConsoleOptions mopts{.width = 20, .record = true,
                                       .force_terminal = true,
                                       .color_system =
                                           rich::ColorSystem::Standard};
            rich::Console mcon(oss6, mopts);
            // Python: print(markup, style="underline") = Text(style=base)
            // with markup spans; C++: from_markup spans + base style
            // (flattened keeps the base as a full-range span, as join does).
            auto mt = rich::text::Text::from_markup(
                std::string("[bold]hi [red]x[/red][/bold]"));
            mt.set_style(rich::parse_style_def("underline"));
            mcon.print(rich::AnyRenderable(mt));
            out += oss6.str();
            auto segs_t = rich::parse_markup(
                std::string_view("hi :smile:"), std::string_view(), true,
                std::string_view("text"));
            std::string plain;
            for (const auto& s : segs_t) plain += s.text;
            out += plain + "\n";
            auto segs_e = rich::parse_markup(
                std::string_view("hi :smile:"), std::string_view(), true,
                std::string_view("emoji"));
            plain.clear();
            for (const auto& s : segs_e) plain += s.text;
            out += plain + "\n";
            out += std::to_string(static_cast<int>(
                      rich::ColorSystem::Standard)) +
                   "|" +
                   std::to_string(static_cast<int>(rich::ColorSystem::Windows)) +
                   "\n";
        }
        std::cout << out;
        return 0;
    } else if (test_name == "parity_api2") {
        // Parity-audit API surface: Style.parse link/none, markup
        // link=/strike/strict tag words, SegmentLines, Layout
        // add_split/children, parse_rgb_hex.
        auto style_repr = [](std::string_view def) {
            try {
                return rich::svg::py_repr_style(rich::parse_style_def(def));
            } catch (const rich::StyleSyntaxError& e) {
                return std::string("StyleSyntaxError: ") + e.what();
            } catch (const std::invalid_argument& e) {
                return std::string("ValueError: ") + e.what();
            }
        };
        auto markup_err = [](std::string_view m) {
            try {
                (void)rich::parse_markup(m, std::string_view(), false,
                                         std::string_view());
                return std::string("<no error>");
            } catch (const rich::MarkupError& e) {
                return std::string("MarkupError: ") + e.what();
            }
        };
        std::string out;
        // (1) Style.parse: link + whole-definition none
        out += style_repr("link https://a.b/path?q=1") + "\n";
        out += style_repr("none") + "\n";
        out += style_repr("bold link https://x") + "\n";
        out += style_repr("link") + "\n";
        out += style_repr("red none") + "\n";
        out += "===\n";
        // (2) markup: link= and strike; invalid span styles silently null
        // (get_style default=Style.null()); unmatched close tags raise
        // MarkupError.
        {
            std::ostringstream ss;
            rich::ConsoleOptions oc{.width = 60, .legacy_windows = false,
                                    .no_color = true};
            rich::Console con(ss, oc);
            con.print(std::string("[link=https://a.b]site[/link] "
                                  "[strike]gone[/strike]"));
            out += ss.str();
        }
        {
            std::ostringstream ss2;
            rich::ConsoleOptions oc2{.width = 60, .legacy_windows = false,
                                     .no_color = true};
            rich::Console con2(ss2, oc2);
            con2.print(std::string("[bold nopecolor]x[/bold nopecolor] "
                                   "[nopecolor]hi[/nopecolor] [link]k[/link] "
                                   "[none]z[/none]"));
            out += ss2.str();
        }
        out += markup_err("hi[/italic]") + "\n";
        out += "===\n";
        // (3) SegmentLines (print appends no end for non-text renderables)
        {
            std::ostringstream ss3;
            rich::ConsoleOptions oc3{.width = 20, .legacy_windows = false,
                                     .no_color = true};
            rich::Console con3(ss3, oc3);
            {
                rich::Style bold;
                bold.bold = true;
                std::vector<std::vector<rich::Segment>> lines{
                    std::vector<rich::Segment>{rich::Segment{"ab", bold},
                                               rich::Segment{"cd", {}}}};
                rich::SegmentLines sl;
                sl.lines = lines;
                sl.new_lines = false;
                con3.print(rich::AnyRenderable(sl));
            }
            {
                rich::Style bold;
                bold.bold = true;
                std::vector<std::vector<rich::Segment>> lines{
                    std::vector<rich::Segment>{rich::Segment{"xy", bold}},
                    std::vector<rich::Segment>{rich::Segment{"zw", {}}}};
                rich::SegmentLines sl;
                sl.lines = lines;
                sl.new_lines = true;
                con3.print(rich::AnyRenderable(sl));
            }
            out += ss3.str();
        }
        out += "===\n";
        // (4) Layout: split_row + add_split + visible children
        {
            rich::layout::LayoutOptions lopts;
            lopts.name = "left";
            lopts.size = 20;
            rich::layout::Layout left(
                rich::AnyRenderable(rich::text::Text("L")), lopts);
            rich::layout::LayoutOptions ropts;
            ropts.name = "right";
            rich::layout::Layout right(
                rich::AnyRenderable(rich::text::Text("R")), ropts);
            rich::layout::LayoutOptions eopts;
            eopts.name = "extra";
            rich::layout::Layout extra(
                rich::AnyRenderable(rich::text::Text("E")), eopts);
            rich::layout::Layout root;
            root.split_row(std::vector<rich::layout::Layout>{left, right});
            root.add_split(std::vector<rich::layout::Layout>{extra});
            std::string names = "[";
            bool first = true;
            for (const auto& ch : root.visible_children()) {
                if (!first) names += ", ";
                first = false;
                names += "'" + ch->name() + "'";
            }
            names += "]";
            out += names + "\n";
            std::ostringstream ss4;
            rich::ConsoleOptions oc4{.width = 60, .height = 5,
                                     .legacy_windows = false, .no_color = true};
            rich::Console con4(ss4, oc4);
            con4.print(rich::AnyRenderable(root));
            out += ss4.str();
        }
        out += "===\n";
        // (5) parse_rgb_hex (message-only errors: Python type names differ)
        {
            auto ct = rich::parse_rgb_hex("ff8000");
            out += "ColorTriplet(red=" + std::to_string(ct.r) +
                   ", green=" + std::to_string(ct.g) + ", blue=" +
                   std::to_string(ct.b) + ")\n";
            auto rgb_err = [](const std::string& s) {
                try {
                    (void)rich::parse_rgb_hex(s);
                    return std::string("<no error>");
                } catch (const std::invalid_argument& e) {
                    return std::string(e.what());
                }
            };
            out += rgb_err("zz1100") + "\n";
            out += rgb_err("ff800") + "\n";
        }
        std::cout << out;
        return 0;
    } else {
        std::cerr << "Unknown test: " << test_name << "\n";
        return 1;
    }

    std::cout << console.export_text();
    return 0;
}
