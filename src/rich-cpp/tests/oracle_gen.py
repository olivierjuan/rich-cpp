import io
import sys
from rich.console import Console
from rich.live import Live
from rich.panel import Panel
from rich.screen import Screen
from rich.table import Table
from rich.columns import Columns
from rich.text import Text
from rich.tree import Tree
from rich.align import Align
from rich.constrain import Constrain
from rich import box
from rich.layout import Layout
from rich.color import parse_rgb_hex
from rich.markup import render as render_markup
from rich.segment import Segment, SegmentLines
from rich.style import Style
from rich.syntax import Syntax

def generate_python_oracle(test_name: str) -> str:
    sink = io.StringIO()
    c = Console(file=sink, width=60, record=True, legacy_windows=False)

    if test_name == "panel_basic":
        c.print(Panel("Hello World", width=20, title="Test"))
    elif test_name == "panel_multiline":
        c.print(Panel("Hello World\nLine 2", width=24, title="Title"))
    elif test_name == "table_basic":
        t = Table(box=box.ROUNDED)
        t.add_column("Name")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
    elif test_name == "rule_basic":
        c.rule("My Rule")
    elif test_name == "columns_basic":
        p1 = Panel("Card 1", width=16, title="A")
        p2 = Panel("Card 2", width=16, title="B")
        c.print(Columns([p1, p2], padding=(0, 2)))
    elif test_name == "box_double":
        c.print(Panel("Double Border", box=box.DOUBLE, width=20, title="Box"))
    elif test_name == "box_heavy":
        c.print(Panel("Heavy Border", box=box.HEAVY, width=20, title="Box"))
    elif test_name == "box_ascii":
        c.print(Panel("ASCII Border", box=box.ASCII, width=20, title="Box"))
    elif test_name == "text_wrap":
        c_small = Console(file=sink, width=20, record=True, legacy_windows=False)
        c_small.print("The quick brown fox jumps over the lazy dog near the riverbank")
        return c_small.export_text()
    elif test_name == "text_wrap_cjk":
        c_small = Console(file=sink, width=20, record=True, legacy_windows=False)
        c_small.print("漢字" * 10 + " abc def")
        return c_small.export_text()
    elif test_name == "text_wrap_emoji":
        # Wide emoji (2 cells) + regional-indicator flags (1 cell each)
        # exercising the generated East-Asian width table.
        c_small = Console(file=sink, width=20, record=True, legacy_windows=False)
        c_small.print("a " + "😀" * 15 + " b " + "🇫🇷" * 4)
        return c_small.export_text()
    elif test_name == "tree_basic":
        t = Tree("Root")
        t.add("Child 1")
        c2 = t.add("Child 2")
        c2.add("Grandchild 2.1")
        t.add("Child 3")
        c.print(t)
    elif test_name == "align_center":
        c.print(Align.center(Panel("Hello World", width=30)))
    elif test_name == "align_right":
        c.print(Align.right(Panel("Hello World", width=30)))
    elif test_name == "align_left":
        c.print(Align.left(Panel("Hello World", width=30)))
    elif test_name == "constrain_basic":
        c.print(Constrain(Panel("Hello World", width=30), 30))
    elif test_name == "layout_row":
        c_l = Console(file=sink, width=40, height=8, record=True, legacy_windows=False)
        root = Layout()
        root.split_row(Layout(name="left", size=20), Layout(name="right"))
        root["left"].update(Panel("Left", width=18, height=8))
        root["right"].update(Panel("Right", width=18, height=8))
        c_l.print(root)
        return c_l.export_text()
    elif test_name == "layout_column":
        c_l = Console(file=sink, width=40, height=10, record=True, legacy_windows=False)
        root = Layout()
        root.split_column(Layout(name="top", ratio=1), Layout(name="bottom", ratio=2))
        root["top"].update(Panel("Top", width=38, height=3))
        root["bottom"].update(Panel("Bottom", width=38, height=7))
        c_l.print(root)
        return c_l.export_text()
    elif test_name == "status_static":
        # Deterministic frame 0 of the "dots" spinner (braille ⠋) with a
        # markup description — equivalent to Status.__rich__() at t=0.
        from rich.spinner import Spinner
        c.print(Spinner("dots", "[bold]Loading[/] data").render(0))
        return c.export_text()
    elif test_name == "live_static":
        # Live's first frame is exactly a plain render of its renderable
        # (LiveRender renders with pad=False; no padding to console width).
        # So the reference is just printing the panel normally.
        p = Panel(Text("Hello World\nLine 2"), width=24, title="Live")
        c.print(p)
        return c.export_text()
    elif test_name == "progress_tracker":
        # Deterministic Progress via get_time=lambda: 100.0 (fixed clock) and
        # auto_refresh=False so nothing renders until stop(). Speed/ETA are
        # unknown ("-:--:--") because no real time elapses between add_task and
        # update under the frozen clock. This validates OUR format contract
        # against Python's actual column layout (description, bar, percentage,
        # ETA) produced by rich.progress.Progress defaults.
        from rich.progress import Progress
        prog = Progress(console=c, auto_refresh=False, get_time=lambda: 100.0)
        t1 = prog.add_task("Downloading", total=100)
        t2 = prog.add_task("Processing", total=200)
        with prog:
            prog.update(t1, completed=42)
            prog.update(t2, completed=137)
        return c.export_text()
    elif test_name == "progress_speed":
        # Rolling-window speed/ETA. Python's Progress binds get_time at
        # construction, so the clock must be advanced explicitly before each
        # update for sample timestamps to differ. Task start at t=100;
        # advance 5s per update:
        #   sample (105, 42) then (110, 42) -> speed = 42 / 5 = 8.4 it/s
        #   (sum skips the first sample); remaining 16 -> ceil(16 / 8.4) = 2
        #   -> ETA "0:00:02". The second task has a single sample, so its ETA
        #   is still "-:--:--" (speed needs >= 2 samples with non-zero span).
        from rich.progress import Progress
        clock = [100.0]
        prog = Progress(console=c, auto_refresh=False, get_time=lambda: clock[0])
        t1 = prog.add_task("Downloading", total=100)
        t2 = prog.add_task("Processing", total=200)
        with prog:
            clock[0] += 5.0
            prog.update(t1, completed=42)
            prog.update(t2, completed=137)
            clock[0] += 5.0
            prog.update(t1, completed=84)
        return c.export_text()
    elif test_name == "export_svg":
        # SVG terminal snapshot: styled markup line + plain line. The default
        # unique_id is derived deterministically (adler32 of segment reprs +
        # title), so output is byte-comparable. Covers: default theme,
        # clear=True (second export renders an empty terminal), MONOKAI
        # theme, strike (line-through CSS), and a link style (no SVG effect).
        from rich.terminal_theme import MONOKAI

        def _content(c2):
            c2.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]")
            c2.print("[strike]gone[/strike] [link=https://a.b]site[/link]")
            c2.print("plain")

        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        _content(c2)
        svg_default = c2.export_svg(title="Rich")
        svg_cleared = c2.export_svg(title="Rich")  # buffer cleared by export
        c3 = Console(file=sink, width=80, record=True, legacy_windows=False)
        _content(c3)
        svg_mono = c3.export_svg(title="Rich", unique_id="mono", theme=MONOKAI)
        return svg_default + "\n===\n" + svg_cleared + "\n===\n" + svg_mono
    elif test_name == "export_html":
        # HTML terminal snapshot: same styled markup + plain content as the
        # export_svg case, exported with default options (class-based styles).
        # Covers: default theme, clear=True, DIMMED_MONOKAI theme (class +
        # inline modes), strike (absent in HTML CSS), link styles (<a> tags).
        from rich.terminal_theme import DIMMED_MONOKAI

        def _content(c2):
            c2.print("[bold red]Hello[/] [on blue]colored[/] [reverse]reversed[/] [dim]dim[/] [italic]it[/] [underline]ul[/]")
            c2.print("[strike]gone[/strike] [link=https://a.b]site[/link]")
            c2.print("plain")

        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        _content(c2)
        html_default = c2.export_html()
        html_cleared = c2.export_html()  # buffer cleared by export
        c3 = Console(file=sink, width=80, record=True, legacy_windows=False)
        _content(c3)
        html_mono = c3.export_html(theme=DIMMED_MONOKAI)
        c4 = Console(file=sink, width=80, record=True, legacy_windows=False)
        _content(c4)
        html_mono_inline = c4.export_html(theme=DIMMED_MONOKAI, inline_styles=True)
        return (
            html_default + "\n===\n" + html_cleared + "\n===\n"
            + html_mono + "\n===\n" + html_mono_inline
        )
    elif test_name == "emoji_basic":
        # Emoji shortcode replacement: known codes, unknown code left verbatim,
        # variant suffixes, inside markup tags.
        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        c2.print("Hello :smile: and :dog: and :notanemoji:")
        c2.print("[bold red]:heart:[/] variant :copyright-emoji: :copyright-text:")
        return c2.export_text()
    elif test_name == "pretty_list":
        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        c2.print([1, 2, 3])
        c2.print(["apple", "banana"])
        c2.print([])
        c2.print(list(range(15, 40)))  # exceeds width -> one item per line
        return c2.export_text()
    elif test_name == "pretty_dict":
        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        c2.print({"a": 1, "b": 2})
        c2.print({})  # empty
        c2.print({f"key{i:02d}": i for i in range(12)})  # exceeds width (sorted keys)
        c2.print({"nums": [1, 2], "other": [3, 4]})  # nested inline
        c2.print({"nums": list(range(15, 40)), "other": [1]})  # nested expanded
        return c2.export_text()
    elif test_name == "pretty_scalars":
        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        c2.print(42)
        c2.print(1.5)
        c2.print(True)
        c2.print(None)
        c2.print((1, "two"))
        c2.print((42,))  # 1-tuple keeps trailing comma
        c2.print([None, 1, None])  # optionals in sequences
        return c2.export_text()
    elif test_name == "pretty_options":
        from rich.pretty import Pretty
        c2 = Console(file=sink, width=40, record=True, legacy_windows=False)
        c2.print(Pretty([1, 2, 3, 4, 5], max_length=2))
        c2.print(Pretty(["a" * 30, "b"], max_string=5))
        c2.print(Pretty([[[1], [2]], [[3]]], max_depth=1))
        c2.print(Pretty([1, 2, 3, 4, 5, 6, 7, 8], expand_all=True))
        c2.print(Pretty([["x" * 20], ["y" * 16]], indent_guides=True))
        return c2.export_text()
    elif test_name == "json_basic":
        from rich.json import JSON
        c2 = Console(file=sink, width=80, record=True, legacy_windows=False)
        c2.print(JSON('{"a": 1, "b": [true, null, "x"], "c": 2.5}'))
        c2.print(JSON('[1, 2, 3]'))
        c2.print(JSON('{}'))
        c2.print(JSON('{"dup": 1, "dup": 2, "s": "hi\\n\\u0041", "f": -0.5, '
                      '"e": 1e2, "wide": "' + "y" * 90 + '"}'))
        c2.print(JSON('{"u": "\\u6f22\\u5b57", "n": NaN, "inf": Infinity}'))
        return c2.export_text()
    elif test_name == "syntax_basic":
        py_code = ("def fib(n):\n"
                   '    """Return the nth Fibonacci number."""\n'
                   "    if n <= 1:\n"
                   "        return n\n"
                   "    a, b = 0, 1\n"
                   "    for _ in range(n - 1):\n"
                   "        a, b = b, a + b\n"
                   "    return a + b\n")
        cpp_code = ("int main() {\n"
                    "    // entry point\n"
                    "    int total = 0;\n"
                    "    for (int i = 1; i <= 10; ++i) {\n"
                    "        total += i;\n"
                    "    }\n"
                    "    return total;\n"
                    "}\n")
        c2 = Console(file=sink, width=40, record=True, legacy_windows=False)
        c2.print(Syntax(py_code, "python"))
        c2.print(Syntax(cpp_code, "cpp", line_numbers=True, start_line=10,
                        highlight_lines={12}))
        c2.print(Syntax("plain text\nwith punctuation, and words like 42\n", "text"))
        c2.print(Syntax(py_code, "python", line_numbers=True, word_wrap=True))
        return c2.export_text()
    elif test_name == "markdown_basic":
        from rich.markdown import Markdown
        doc = (
            "# Heading One\n"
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
            "```\n"
        )
        c2 = Console(file=sink, width=60, record=True, legacy_windows=False)
        c2.print(Markdown(doc, hyperlinks=False))
        return c2.export_text()
    elif test_name == "markdown_extras":
        from rich.markdown import Markdown
        doc = (
            "Alpha\n"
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
            "![](https://example.com/deep/path/image.png)\n"
        )
        c2 = Console(file=sink, width=60, record=True, legacy_windows=False)
        c2.print(Markdown(doc, hyperlinks=False))
        return c2.export_text()
    elif test_name == "progress_bar_basic":
        # Reference rendering of rich::progress::ProgressBar (green fill /
        # dim empty / cyan percentage) via rich markup, at several fill
        # levels including the 0% and 100% edges.
        def bar(completed, total=100, width=30):
            filled = completed * width // total
            empty = width - filled
            pct = str(completed * 100 // total) + "%"
            if len(pct) < 4:
                pct = " " * (4 - len(pct)) + pct
            return ("[bold green]" + "█" * filled + "[/bold green]"
                    + "[dim bright_black]" + "░" * empty + "[/dim bright_black]"
                    + "[bold bright_cyan] " + pct + "[/bold bright_cyan]")
        c2 = Console(file=sink, width=60, record=True, legacy_windows=False)
        for done in (0, 25, 50, 75, 100):
            c2.print(bar(done))
        return c2.export_text()
    elif test_name == "markup_basic":
        c2 = Console(file=sink, width=60, record=True, legacy_windows=False)
        c2.print("[b]B[/b] [i]I[/i] [u red]U[/] [on yellow]Y[/] [b]n[bold]ested[/][/b] [[bracket]]")
        return c2.export_text()
    elif test_name == "padding_basic":
        from rich.padding import Padding
        c2 = Console(file=sink, width=40, record=True, legacy_windows=False)
        c2.print(Padding(Text("line one here\nline two here"), pad=2))
        c2.print(Padding(Text("pipe line\nsecond line"), pad=1))
        return c2.export_text()
    elif test_name == "track_basic":
        from rich.progress import Progress
        prog = Progress(console=c, auto_refresh=False, get_time=lambda: 100.0)
        with prog:
            t = prog.add_task("Processing", total=8)
            for _ in range(8):
                prog.advance(t)
        return c.export_text()
    elif test_name == "style_sgr":
        # Raw SGR stream: forced terminal, truecolor, no_color off. Compare
        # sink bytes directly (not export_text): one print per line.
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False,
                     legacy_windows=False)
        c2.print("[red]a[/][bright_red]b[/]")
        c2.print("[color(196)]a[/][on color(27)]b[/]")
        c2.print("[#ff8800]a[/][on #00ff88]b[/]")
        c2.print("[rgb(200,100,50)]a[/][on rgb(10,20,30)]b[/]")
        c2.print("[bold strike reverse]a[/]")
        c2.print("[blink blink2 conceal underline2 frame encircle overline]a[/]")
        c2.print("[default]a[/][on default]b[/]")
        c2.print("[b]alias[/bold]")
        return sink2.getvalue()
    elif test_name == "style_sgr_256":
        # Same raw-SGR compare under the 256-color (EightBit) system: truecolor
        # colors are downgraded (colorsys HLS + cube), color(N) passes, the
        # gray branch hits index 241.
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, force_terminal=True,
                     color_system="256", no_color=False,
                     legacy_windows=False)
        c2.print("[rgb(200,100,50)]a[/]")
        c2.print("[color(196)]b[/]")
        c2.print("[red]c[/]")
        c2.print("[on rgb(200,100,50)]d[/]")
        c2.print("[rgb(100,100,100)]e[/]")
        return sink2.getvalue()
    elif test_name == "log_basic":
        # Console.log with an injected clock (get_datetime) is fully
        # deterministic: time column, omitted repeated time, styled message,
        # fold at the message width, empty log, and the auto-resolved
        # caller path column (oracle_gen.py:<line>).
        from datetime import datetime
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, record=True, legacy_windows=False,
                     get_datetime=lambda: datetime(2026, 7, 22, 21, 53, 33))
        c2.log("hello world", 42)
        c2.log("hello world", 42)
        c2.log("[red]styled[/] message")
        c2.log("a" * 50)
        c2.log()
        return sink2.getvalue()
    elif test_name == "log_sgr":
        # Raw SGR bytes for the log grid: time cell is dim+cyan (two runs:
        # text + pad space), repeated time is blanked but stays styled.
        # log_path=False: with a path, Python wraps the path cell in an OSC 8
        # hyperlink whose id is a non-deterministic counter, so the path is
        # covered by log_basic (export_text strips links) instead.
        from datetime import datetime
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False, log_path=False,
                     legacy_windows=False,
                     get_datetime=lambda: datetime(2026, 7, 22, 21, 53, 33))
        c2.log("[red]hello[/] world")
        c2.log("again")
        return sink2.getvalue()
    elif test_name == "logging_basic":
        # rich.logging.RichHandler: record.created drives the time cell
        # (fixed floats -> deterministic), level column (ljust 8, themed
        # logging.level.<name>), path:line column, ReprHighlighter + the
        # HTTP-verb keywords (logging.keyword), markup=True message.
        # log_time_format set explicitly (locale-independent strftime).
        import logging
        from rich.logging import RichHandler
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, record=True, legacy_windows=False)
        handler = RichHandler(console=c2, show_time=True,
                              omit_repeated_times=False, show_level=True,
                              show_path=True, markup=True,
                              log_time_format="[%H:%M:%S]")
        def emit(levelnum, msg, created, path, lineno):
            rec = logging.LogRecord("test", levelnum, path, lineno,
                                    msg, (), None)
            rec.created = created
            handler.emit(rec)
        emit(logging.INFO, "GET /api/users 200", 1784750013.0, "app.py", 10)
        emit(logging.DEBUG, "[bold]debug message[/bold]", 1784750014.0,
             "src/main.py", 42)
        emit(logging.WARNING, "plain warning", 1784750015.0,
             "src/main.py", 43)
        return sink2.getvalue()
    elif test_name == "inspect_basic":
        # rich.inspect: signature/doc omitted (instance, not callable),
        # value panel (Pretty), sorted fields (non-callables first: the
        # raising property sorts with value=None), error row, callable row
        # with signature + doc (methods=True).
        from rich import inspect as rich_inspect
        class Widget:
            """A sample widget."""

            def __init__(self):
                self.count = 3
                self.label = "hi"

            def __repr__(self):
                return "Widget()"

            @property
            def boom(self):
                raise ValueError("nope")

            def method(self, a, b=2):
                """The method."""
                return a + b

        w = Widget()
        rich_inspect(w, console=c, title="[b]Widget[/b]", methods=True)
        return c.export_text()
    elif test_name == "theme_push":
        # Theme system: default theme (log.time = dim cyan, rule.line =
        # bright green); push_theme (inherit) overlays names on the stack
        # top; pop_theme restores. get_datetime advances one second per
        # call so omit_repeated_times does not blank the styled time column.
        from datetime import datetime, timedelta
        from rich.theme import Theme
        tick = [datetime(2026, 7, 22, 21, 53, 32)]
        def dt():
            tick[0] += timedelta(seconds=1)
            return tick[0]
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False, log_path=False,
                     legacy_windows=False, get_datetime=dt)
        c2.log("default")
        c2.rule("sep")
        c2.push_theme(Theme({"log.time": "bold red", "rule.line": "bright_blue"}))
        c2.log("themed")
        c2.rule("sep")
        c2.pop_theme()
        c2.log("restored")
        c2.rule("sep")
        return sink2.getvalue()
    elif test_name == "capture_basic":
        # Capture: prints inside the scope are diverted to cap.get() — not
        # written to the file and not recorded. Second half proves the
        # captured render carries the console's SGR (force_terminal).
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=60, record=True, legacy_windows=False)
        with c3.capture() as cap:
            c3.print("[bold]captured[/]")
            c3.print("plain")
        out = cap.get() + "file[" + sink3.getvalue() + "]rec[" + c3.export_text() + "]"
        c3.print("after")
        out += c3.export_text()
        sink4 = io.StringIO()
        c4 = Console(file=sink4, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False, legacy_windows=False)
        with c4.capture() as cap4:
            c4.print("[bold]sgr[/]")
        return out + "sgr[" + cap4.get() + "]"
    elif test_name == "screen_basic":
        # Screen: shaped to width x console height — short lines padded to
        # width, tall content cropped, no trailing newline.
        sink5 = io.StringIO()
        c5 = Console(file=sink5, width=20, height=5, record=True, legacy_windows=False)
        c5.print(Screen(Panel(Text("Hi"), width=20)))
        c5.print(Screen(Text("l1\nl2\nl3\nl4\nl5\nl6\nl7")))
        return c5.export_text()
    elif test_name == "control_basic":
        # Control codes: bytes land in the file only for terminals
        # (force_terminal); export_text() filters control segments by
        # default, so compare the stream bytes. The Console.control() path
        # is no-op on dumb terminals — override TERM via _environ.
        import os
        from rich.control import Control, escape_control_codes, strip_control_codes
        from rich.segment import ControlType
        sink6 = io.StringIO()
        c6 = Console(file=sink6, width=60, height=25, force_terminal=True,
                     record=True, no_color=False, legacy_windows=False)
        c6.print(Control.bell())
        c6.print(Control.home())
        c6.print(Control.move(2, 3))
        c6.print(Control.move(-1, -2))
        c6.print(Control.move_to(4, 5))
        c6.print(Control.move_to_column(7))
        c6.print(Control.move_to_column(7, 2))
        c6.print(Control.clear())
        c6.print(Control.show_cursor(False))
        c6.print(Control.alt_screen(True))
        c6.print(Control.title("hello"))
        c6.print(Control((ControlType.ERASE_IN_LINE, 2)))
        part1 = sink6.getvalue()
        env = dict(os.environ)
        env["TERM"] = "xterm-256color"
        sink7 = io.StringIO()
        c7 = Console(file=sink7, width=60, height=25, force_terminal=True,
                     record=True, no_color=False, legacy_windows=False, _environ=env)
        c7.control(Control.move(1, 1))
        c7.control(Control.home())
        part2 = sink7.getvalue()
        part3 = (
            "esc:" + escape_control_codes("\x07\x08\x0b\x0c\r")
            + "|st:" + strip_control_codes("a\x07b\x08c") + "|"
        )
        return part1 + "SEP" + part2 + "SEP" + part3
    elif test_name == "colorfile_basic":
        # rich._palettes + rich.color (ANSI_COLOR_NAMES, rich 15.0.0 — no
        # colorfile.py in this release): Palette.match() indices, then raw
        # SGR proving the 235-entry name table ("grey23" -> 237) end-to-end.
        from rich._palettes import (
            EIGHT_BIT_PALETTE,
            STANDARD_PALETTE,
            WINDOWS_PALETTE,
        )
        parts = []
        for r, g, b in [
            (12, 34, 56),
            (237, 1, 2),
            (0, 0, 0),
            (255, 255, 255),
            (127, 127, 127),
        ]:
            parts.append(str(EIGHT_BIT_PALETTE.match((r, g, b))))
        for r, g, b in [(200, 100, 50), (0, 0, 0), (255, 255, 255)]:
            parts.append(str(STANDARD_PALETTE.match((r, g, b))))
        for r, g, b in [(12, 34, 56), (237, 1, 2), (100, 200, 100)]:
            parts.append(str(WINDOWS_PALETTE.match((r, g, b))))
        parts.append("SEP")
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False,
                     legacy_windows=False)
        c2.print("[grey23]x[/][on dark_red]y[/]")
        c2.print("[deep_pink3]a[/][bright_red]b[/]")
        return "".join(parts) + sink2.getvalue()
    elif test_name == "fileproxy_basic":
        # rich.file_proxy.FileProxy + rich._null_file.NullFile: partial-line
        # buffering, ANSI-decoded complete lines, raw-string flush.
        from rich._null_file import NULL_FILE
        from rich.file_proxy import FileProxy
        c_fp = Console(file=io.StringIO(), width=60, record=True,
                       legacy_windows=False)
        proxy = FileProxy(c_fp, io.StringIO())
        proxy.write("partial")
        proxy.write(" line1\n")
        proxy.write("\x1b[1mstyled\x1b[0m and \x1b[31mred\x1b[0m line2\n")
        proxy.write("two\nlines\nin one write")
        proxy.flush()
        out = c_fp.export_text()
        out += (
            "NF:"
            + str(NULL_FILE.fileno())
            + ","
            + str(NULL_FILE.write("x"))
            + ","
            + str(len(NULL_FILE.readlines()))
            + ","
            + str(NULL_FILE.tell())
            + ","
            + str(int(NULL_FILE.isatty()))
            + ","
            + str(int(NULL_FILE.writable()))
            + ","
            + str(int(NULL_FILE.readable()))
            + ","
            + str(NULL_FILE.seek(123))
        )
        return out
    elif test_name == "from_ansi_basic":
        # rich.text.Text.from_ansi (AnsiDecoder): SGR state machine,
        # 256/truecolor colors, lenient invalid codes, CR truncation,
        # multi-line join under a base style.
        t = Text.from_ansi(
            "\x1b[1mbold\x1b[0m normal\n"
            "\x1b[38;5;196mred8\x1b[38;2;10;20;30mrgb\x1b[0m\n"
            "\x1b[48;5;237;99mgarbage\x1b[31;33m last\n"
            "over\r written\n"
            "plain",
            style="italic",
        )
        c3 = Console(file=io.StringIO(), width=60, record=True,
                     legacy_windows=False)
        c3.print(t)
        return c3.export_text()
    elif test_name == "highlighter_basic":
        # Raw SGR stream (force_terminal truecolor): the built-in
        # highlighters. print() flattens Text (base style dropped), so the
        # visible output is spans-only — compare sink bytes directly.
        from rich.highlighter import (
            ReprHighlighter,
            JSONHighlighter,
            ISO8601Highlighter,
            NullHighlighter,
        )
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False,
                     legacy_windows=False)
        c2.print(ReprHighlighter()(
            "{'name': 'apple', 'count': 1, 'ok': True, 'n': None}"))
        c2.print(ReprHighlighter()("[1, 2.5, -3, 1.5e10, 0x1F, 2+3j]"))
        c2.print(ReprHighlighter()(
            "127.0.0.1 2001:db8::1 /foo/bar.py https://ex.org/x?a=1"))
        c2.print(JSONHighlighter()(
            '{"name": "apple", "count": 1, "flag": true, "z": null, '
            '"nested": {"a": [1, 2]}}'))
        c2.print(ISO8601Highlighter()("2008-08-30 17:21:59"))
        c2.print(ISO8601Highlighter()("2008-08-30T01:45:36.123Z"))
        c2.print(ISO8601Highlighter()("2008-W35-6"))
        c2.print(NullHighlighter()("nothing here 123"))
        return sink2.getvalue()
    elif test_name == "text_extras_basic":
        # Full Text semantics (base style, justify, overflow HONORED):
        # console.print flattens Text through Text(" ").join([t]), so these
        # go through render_lines + _render_buffer instead — the same
        # pipeline a container (Panel/Group) uses.
        def show(t, w):
            nonlocal te_out
            c2 = Console(file=io.StringIO(), width=w, height=25,
                         force_terminal=True, color_system="truecolor",
                         no_color=False, legacy_windows=False)
            lines = c2.render_lines(t, c2.options.update(width=w), pad=False)
            te_out += "".join(c2._render_buffer(line) + "\n" for line in lines)

        te_out = ""
        show(Text("the quick brown fox jumps over the lazy dog",
                  justify="full"), 40)
        t = Text("the quick brown fox jumps over the lazy dog",
                 justify="full")
        t.stylize("bold", 0, 20)
        show(t, 40)
        show(Text("the quick brown fox jumps over the lazy dog",
                  style="red", justify="full"), 40)
        t = Text("hi", justify="center")
        t.stylize("bold", 0, 2)
        show(t, 10)
        t = Text("hi", justify="right")
        t.stylize("italic", 0, 2)
        show(t, 10)
        t = Text("hi", justify="left")
        t.stylize("underline", 1, 2)
        show(t, 10)
        t = Text("hi", style="red")
        t.stylize("bold", 0, 1)
        show(t, 10)
        t = Text("helloxxxxxxxxxxxxx world", overflow="ellipsis")
        t.stylize("red", 0, 5)
        show(t, 12)
        t = Text("helloxxxxxxxxxxxxx world", overflow="crop")
        t.stylize("red", 0, 5)
        show(t, 12)
        t = Text("xxxxxxxxxxxxxxxxxxxxx yyy", overflow="fold")
        t.stylize("blue", 0, 5)
        show(t, 10)
        t = Text("ab\ncd")
        t.stylize("bold", 0, 4)
        show(t, 20)
        t = Text("a\tbb")
        t.stylize("bold", 1, 3)
        show(t, 20)
        show(Text("a\tbb"), 20)
        show(Text.assemble(("he", "bold"), ("llo", "italic"), " world"), 20)
        show(Text.styled("abc", "bold red"), 20)
        t = Text("apple banana")
        t.highlight_regex(r"(?P<f>\w+) (?P<s>\w+)", "green",
                         style_prefix="t.")
        show(t, 20)
        t = Text("abc   \n  def  ")
        t.stylize("bold", 0, 3)
        show(t, 20)
        show(Text("the  quick fox", justify="full"), 20)
        return te_out
    elif test_name == "text_advanced":
        # Advanced Text public API (rich 15.0.0): mutate a Text, then render
        # it through render_lines (full base-style/justify semantics, raw
        # SGR) — console.print would flatten the base style.
        def show(t, w):
            nonlocal ta_out
            c2 = Console(file=io.StringIO(), width=w, height=25,
                         force_terminal=True, color_system="truecolor",
                         no_color=False, legacy_windows=False)
            lines = c2.render_lines(t, c2.options.update(width=w), pad=False)
            ta_out += "".join(c2._render_buffer(line) + "\n" for line in lines)

        ta_out = ""
        # rstrip + set_length
        t = Text("  hello   ")
        t.rstrip()
        show(t, 40)
        t = Text("abcdef")
        t.set_length(3)
        show(t, 40)
        t = Text("abcdef")
        t.set_length(10)
        show(t, 40)
        # rstrip_end (public form of the wrap internal)
        t = Text("abcde   ")
        t.stylize("bold", 0, 5)
        t.rstrip_end(6)
        show(t, 40)
        # right_crop / remove_suffix with a span crossing the cut
        t = Text("abcdefghij")
        t.stylize("red", 2, 8)
        t.right_crop(4)
        show(t, 40)
        t = Text("foo-bar")
        t.stylize("green", 0, 3)
        t.remove_suffix("-bar")
        show(t, 40)
        # pad (span shift) + align
        t = Text("hi")
        t.stylize("bold", 0, 2)
        t.pad(2, "*")
        show(t, 40)
        t = Text("abc")
        t.align("left", 12, ".")
        show(t, 40)
        t = Text("abc")
        t.align("center", 11, ".")
        show(t, 40)
        t = Text("abc")
        t.align("right", 12, ".")
        show(t, 40)
        # truncate: fold (default), crop, ellipsis, pad, multibyte
        t = Text("hello world this is long")
        t.truncate(10)
        show(t, 40)
        t = Text("hello world this is long")
        t.truncate(10, overflow="crop")
        show(t, 40)
        t = Text("hello world this is long")
        t.truncate(10, overflow="ellipsis")
        show(t, 40)
        t = Text("abc")
        t.truncate(8, pad=True)
        show(t, 40)
        t = Text("héllo wörld wide")
        t.stylize("red", 0, 3)
        t.truncate(8, overflow="ellipsis")
        show(t, 40)
        # split / divide (spans preserved across the cuts)
        t = Text("a\nbb\nccc\ndddd")
        t.stylize("bold", 1, 7)
        for line in t.split():
            show(line, 40)
        t = Text("x=1\ny=2")
        for line in t.split(include_separator=True):
            show(line, 40)
        t = Text("a\nb\n")
        for line in t.split(allow_blank=True):
            show(line, 40)
        t = Text("abcdefghij")
        t.stylize("italic", 3, 7)
        for line in t.divide([4, 7]):
            show(line, 40)
        t = Text("你好world")
        t.stylize("red", 0, 2)
        for line in t.divide([2, 4]):
            show(line, 40)
        # join (separator base style + spans)
        sep = Text(" | ", style="red")
        show(sep.join([Text("a"), Text("bb"), Text("ccc")]), 40)
        show(Text("").join([Text("x", style="blue"), Text("y")]), 40)
        # expand_tabs (spans covering tabs extend over the spaces)
        t = Text("a\tbb\tcc")
        t.stylize("bold", 0, 6)
        t.expand_tabs()
        show(t, 40)
        t = Text("l1\n\tl2\t\tend")
        t.expand_tabs(4)
        show(t, 40)
        # highlight_words (ordered alternation, case-insensitive)
        t = Text("the THE the fox the")
        n = t.highlight_words(["the"], "red")
        show(t, 40)
        ta_out += f"count={n}\n"
        t = Text("Foo bar FooBar foo")
        n = t.highlight_words(["foo", "FooBar"], "green", case_sensitive=False)
        show(t, 40)
        ta_out += f"count={n}\n"
        # get_style_at_offset (base + covering spans, half-open)
        t = Text("abcdef")
        t.stylize("red", 1, 3)
        t.stylize("bold", 2, 5)
        for off in (0, 1, 2, 3, 5, -1):
            show(Text.styled("X", t.get_style_at_offset(c, off)), 40)
        # extend_style (trailing spaces inherit the end-touching spans)
        t = Text("abc", style="red")
        t.extend_style(3)
        show(t, 40)
        # append_tokens / copy_styles
        t = Text("pre ")
        t.append_tokens([("mid", "bold"), ("plain", None)])
        show(t, 40)
        src = Text("abcdef")
        src.stylize("magenta", 1, 4)
        dst = Text("abcdef")
        dst.copy_styles(src)
        show(dst, 40)
        # plain setter trims spans
        t = Text("abcdefghijklmn")
        t.stylize("yellow", 4, 12)
        t.plain = "abcde"
        show(t, 40)
        # with_indent_guides (auto-detected + explicit size, blank lines)
        t = Text("def f():\n    a = 1\n    if a:\n        b = 2\n\n    c = 3\n")
        show(t.with_indent_guides(), 40)
        t = Text("x = 1\n    y = 2\n")
        show(t.with_indent_guides(indent_size=4), 40)
        # fit
        for line in Text("hello\nworld").fit(4):
            show(line, 40)
        # detect_indentation
        ta_out += f"indent={Text('    a\n        b\n  c').detect_indentation()}\n"
        ta_out += f"indent={Text('abc\n  def').detect_indentation()}\n"
        # copy / blank_copy metadata
        t = Text("xy", style="cyan", justify="center")
        cp = t.copy()
        cp.append("z")
        show(cp, 20)
        bc = t.blank_copy("qq")
        bc.stylize("bold", 0, 2)
        show(bc, 20)
        return ta_out
    elif test_name == "table_extras":
        # show_footer / caption / row_styles (geometry) / expand /
        # add_section. Box pinned to box.ROUNDED on both sides (Python 15.0.0
        # default is HEAVY_HEAD; the C++ default stays box.ROUNDED by design).
        t = Table(box=box.ROUNDED, show_footer=True)
        t.add_column("Name", footer="nm")
        t.add_column("Age", footer="ag", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        t = Table(box=box.ROUNDED)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        t.caption = "My Caption"
        c.print(t)
        t = Table(box=box.ROUNDED, row_styles=["dim", "bold"])
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        t.add_row("5", "6")
        c.print(t)
        t = Table(box=box.ROUNDED, expand=True)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        c.print(t)
        t = Table(box=box.ROUNDED)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_section()
        t.add_row("3", "4")
        c.print(t)
        t = Table(box=box.SQUARE, expand=True)
        t.add_column("A")
        t.add_column("B")
        t.add_column("C")
        t.add_row("x", "y", "z")
        c.print(t)
        return c.export_text()
    elif test_name == "box_variants":
        # All 19 box variants of rich 15.0.0, one table each: header row
        # (head_* edges), head_row separator, mid data rows, row separator
        # (section), foot_row separator + foot_* footer row, bottom. The
        # MINIMAL*/SIMPLE*/HEAVY_HEAD/EDGE/DOMAIN variants differ across
        # those glyph rows, so this pins every field of every box.
        for n in ["ASCII", "ASCII2", "ASCII_DOUBLE_HEAD", "SQUARE",
                  "SQUARE_DOUBLE_HEAD", "MINIMAL", "MINIMAL_HEAVY_HEAD",
                  "MINIMAL_DOUBLE_HEAD", "SIMPLE", "SIMPLE_HEAD",
                  "SIMPLE_HEAVY", "HORIZONTALS", "ROUNDED", "HEAVY",
                  "HEAVY_EDGE", "HEAVY_HEAD", "DOUBLE", "DOUBLE_EDGE",
                  "MARKDOWN"]:
            t = Table(box=getattr(box, n), show_footer=True)
            t.add_column("Name", footer="nm")
            t.add_column("Age", footer="ag", justify="right")
            t.add_row("Alice", "30")
            t.add_section()
            t.add_row("Bob", "25")
            c.print(t)
        return c.export_text()
    elif test_name == "table_advanced":
        # Table advanced parameters (rich 15.0.0): styles (SGR console),
        # plain-headed boxes, show_edge/show_lines/leading, padding/
        # pad_edge/collapse_padding, table width/min_width, column
        # width/ratio/min_width/max_width, no_wrap (+crop/ellipsis),
        # vertical alignment, Table.grid, end_section, long-cell wrap.
        # Boxes pinned explicitly (C++ default stays box.ROUNDED).
        out = ""
        # -- style cases: forced-terminal SGR console (styles byte-visible)
        sink = io.StringIO()
        c2 = Console(file=sink, width=60, height=25, record=False,
                     legacy_windows=False, force_terminal=True,
                     color_system="truecolor", no_color=False)
        t = Table(box=box.ROUNDED, title="T", style="red", border_style="blue",
                  header_style="green", footer_style="cyan", show_footer=True)
        t.add_column("Name", style="magenta")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25", style="on grey23")
        c2.print(t)
        t = Table(box=box.ROUNDED, title="TT", title_justify="left",
                  caption="CC", caption_justify="right",
                  title_style="bright_red", caption_style="bright_green",
                  row_styles=["dim", "bold"])
        t.add_column("A", header_style="yellow", footer_style="magenta")
        t.add_column("B", style="bright_cyan")
        t.add_row("1", "2")
        t.add_row("3", "4")
        t.show_footer = True
        c2.print(t)
        out += sink.getvalue()
        sink.close()
        # -- plain-headed boxes (show_header=False substitutes head glyphs)
        t = Table(box=box.ROUNDED, show_header=False)
        t.add_column("Name")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        t = Table(box=box.HEAVY_HEAD, show_header=False)
        t.add_column("Name")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        t = Table(box=box.HEAVY_HEAD)
        t.add_column("Name")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        # -- show_edge=False / show_lines / leading
        t = Table(box=box.ROUNDED, show_edge=False)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        c.print(t)
        t = Table(box=box.ROUNDED, show_lines=True)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        t.add_row("5", "6")
        c.print(t)
        t = Table(box=box.ROUNDED, leading=2)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        c.print(t)
        # -- padding variants
        t = Table(box=box.ROUNDED, padding=(1, 1, 1, 1))
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        c.print(t)
        t = Table(box=box.ROUNDED, pad_edge=False, collapse_padding=True,
                  padding=(1, 1, 1, 1))
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        t.add_row("3", "4")
        c.print(t)
        # -- table width / min_width (width implies expand)
        t = Table(box=box.ROUNDED, width=30)
        t.add_column("Name")
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        t = Table(box=box.ROUNDED, min_width=50)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2")
        c.print(t)
        # -- column width / ratio / min_width / max_width
        t = Table(box=box.ROUNDED)
        t.add_column("Name", width=6)
        t.add_column("Age", justify="right")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        t = Table(box=box.ROUNDED, expand=True)
        t.add_column("A", ratio=1)
        t.add_column("B", ratio=2)
        t.add_row("1", "2")
        t.add_row("33", "444")
        c.print(t)
        t = Table(box=box.ROUNDED)
        t.add_column("A", min_width=4)
        t.add_column("B", max_width=5)
        t.add_row("1", "23456789")
        t.add_row("3", "4")
        c.print(t)
        # -- no_wrap columns (ellipsis and crop)
        t = Table(box=box.ROUNDED)
        t.add_column("Long", no_wrap=True)
        t.add_column("Other")
        t.add_row("This is a very long header", "x")
        t.add_row("short", "y")
        c.print(t)
        t = Table(box=box.ROUNDED)
        t.add_column("Long", no_wrap=True, overflow="crop")
        t.add_column("Other")
        t.add_row("Another long header text here", "x")
        t.add_row("short", "y")
        c.print(t)
        # -- vertical alignment with multiline cells
        t = Table(box=box.ROUNDED)
        t.add_column("A", vertical="middle")
        t.add_column("B", vertical="bottom")
        t.add_row("top\nsecond", "single")
        t.add_row("a", "line1\nline2\nline3")
        c.print(t)
        # -- Table.grid (box=None: no padding, no lines)
        t = Table.grid("Name", "Age")
        t.add_row("Alice", "30")
        t.add_row("Bob", "25")
        c.print(t)
        # -- end_section (per-row and add_section)
        t = Table(box=box.ROUNDED)
        t.add_column("A")
        t.add_column("B")
        t.add_row("1", "2", end_section=True)
        t.add_row("3", "4")
        t.add_row("5", "6")
        t.add_section()
        t.add_row("7", "8")
        c.print(t)
        # -- long-cell wrap with default ellipsis
        t = Table(box=box.ROUNDED, width=24)
        t.add_column("A")
        t.add_column("B")
        t.add_row("the quick brown fox jumps", "over the lazy dog here")
        c.print(t)
        return out + c.export_text()
    elif test_name == "layout_tree":
        # Layout.tree() (hierarchy as a Tree of grid-table summary labels),
        # named region lookup (layout[name]) + update(), and invisible
        # children (excluded from rendering, present in tree()).
        c_t = Console(file=sink, width=60, height=25, record=True,
                      legacy_windows=False)
        layout = Layout()
        layout.split_column(
            Layout(name="header", size=3),
            Layout(ratio=1, name="main"),
            Layout(size=10, name="footer"),
        )
        layout["main"].split_row(Layout(name="side"), Layout(name="body", ratio=2))
        layout["body"].split_row(Layout(name="content", ratio=2), Layout(name="s2"))
        layout["s2"].split_column(
            Layout(name="top"), Layout(name="middle"), Layout(name="bottom")
        )
        c_t.print(layout.tree)
        layout2 = Layout()
        layout2.split_column(
            Layout("AAA", name="top", size=2),
            Layout("BBB", name="bottom", size=2),
        )
        c_t.print(layout2)
        layout2["bottom"].update("UPDATED-CONTENT")
        c_t.print(layout2)
        layout3 = Layout()
        layout3.split_row(
            Layout("V", name="vis"),
            Layout(name="hidden", visible=False),
        )
        c_t.print(layout3.tree)
        c_t.print(layout3)
        return c_t.export_text()
    elif test_name == "panel_extras":
        # subtitle / style / border_style / expand / fit / height — raw SGR
        # (styles are byte-visible; geometry covers expand/fit/height).
        sink = io.StringIO()
        c = Console(file=sink, width=60, height=25, record=False,
                    legacy_windows=False, force_terminal=True,
                    color_system="truecolor", no_color=False)
        c.print(Panel("Hello World", style="red"))
        c.print(Panel("Content here", subtitle="Subtitle", style="dim"))
        c.print(Panel.fit("Short"))
        c.print(Panel.fit("Shorter content", title="FitTitle"))
        c.print(Panel("X", width=30, subtitle="Sub"))
        c.print(Panel("Line", height=6, title="H"))
        c.print(Panel("A", style="bold", border_style="red"))
        c.print(Panel("No Style Plain"))
        return sink.getvalue()
    elif test_name == "rule_extras":
        # characters / style / align — raw SGR (dash style is byte-visible).
        from rich.rule import Rule as RuleR
        sink = io.StringIO()
        c = Console(file=sink, width=60, height=25, record=False,
                    legacy_windows=False, force_terminal=True,
                    color_system="truecolor", no_color=False)
        c.print(RuleR("My Rule"))
        c.print(RuleR("X", characters="*"))
        c.print(RuleR("X", characters="\u2501"))
        c.print(RuleR("X", style="red"))
        c.print(RuleR("X", style="bold"))
        c.print(RuleR("X", align="left"))
        c.print(RuleR("X", align="right"))
        c.print(RuleR(characters="*"))
        c.print(RuleR("A" * 50))
        c.print(RuleR("B" * 50, align="left"))
        c.print(RuleR("C" * 50, align="right"))
        c.print(RuleR("[bold]Bold[/]"))
        c.print(RuleR("Mix", characters="--", style="green"))
        return sink.getvalue()
    elif test_name == "tree_extras":
        # guide_style / expanded / hide_root — raw SGR (guide colors are
        # byte-visible; theme tree/tree.line are null on both sides).
        sink = io.StringIO()
        c = Console(file=sink, width=60, height=25, record=False,
                    legacy_windows=False, force_terminal=True,
                    color_system="truecolor", no_color=False)
        t = Tree("root")
        a = t.add("alpha")
        a.add("alpha-1")
        a.add("alpha-2")
        t.add("beta")
        t.add("gamma")
        c.print(t)
        t = Tree("root", guide_style="red")
        t.add("a")
        t.add("b")
        c.print(t)
        t = Tree("root", guide_style="bold")
        t.add("a").add("a-1")
        t.add("b")
        c.print(t)
        t = Tree("root")
        a = t.add("alpha", expanded=False)
        a.add("hidden-1")
        a.add("hidden-2")
        t.add("beta")
        c.print(t)
        t = Tree("root", hide_root=True)
        t.add("a")
        t.add("b")
        c.print(t)
        t = Tree("[bold]root[/]", style="green")
        c1 = t.add("child", guide_style="magenta")
        c1.add("grand")
        t.add("leaf")
        c.print(t)
        t = Tree("only")
        t.add("kid")
        c.print(t)
        return sink.getvalue()
    elif test_name == "columns_extras":
        # expand / equal / column_first / right_to_left / width / title /
        # padding — raw SGR (str items pass through console.render_str, so
        # the 18-digit items are auto-highlighted by the default
        # ReprHighlighter — byte-identical to the C++ ReprHighlighter).
        sink = io.StringIO()
        c = Console(file=sink, width=60, height=25, record=False,
                    legacy_windows=False, force_terminal=True,
                    color_system="truecolor", no_color=False)
        c.print(Columns(["aaaa", "bb", "cccccccc"]))
        c.print(Columns(["aaaa", "bb", "cccccccc"], expand=True))
        c.print(Columns(["aaaa", "bb", "cccccccc"], equal=True))
        c.print(Columns(["i1", "i2", "i3", "i4", "i5", "i6"], column_first=True))
        c.print(Columns(["i1", "i2", "i3", "i4", "i5", "i6"], column_first=True,
                        expand=True))
        c.print(Columns([f"{n}" * 18 for n in range(1, 6)]))
        c.print(Columns(["aaaa", "bb", "cccccccc"], align="right"))
        c.print(Columns(["a" * 12, "b" * 12, "c" * 12, "d" * 12, "e" * 12,
                         "f" * 12, "gg", "hh"], align="right"))
        c.print(Columns(["a" * 12, "b" * 12, "c" * 12, "d" * 12, "e" * 12,
                         "f" * 12, "gg", "hh"], align="center"))
        c.print(Columns(["aaaa", "bb", "cccccccc"], title="Titled"))
        c.print(Columns(["aaaa", "bb", "cccccccc"], width=6))
        c.print(Columns(["aaaa", "bb", "cccccccc"], right_to_left=True))
        c.print(Columns(["aaaa", "bb", "cccccccc"], padding=(1, 2)))
        c.print(Columns(["aaaa", "bb", "cccccccc"], padding=(1, 2), expand=True))
        c.print(Columns([Text("aaaa", style="red"),
                         Text("bb", style="bold green"),
                         Text("cccccccc", style="cyan")]))
        return sink.getvalue()
    elif test_name == "progress_extras":
        # Progress custom columns + pulse + transfer mode. Frozen clocks keep
        # every value deterministic: spinner frame 0, pulse offset fixed,
        # speed samples exact. no_color=False is explicit so the pulse renders
        # all-bar segments (Python: color_system None + no_color False ->
        # " " if no_color else bar => bars on both halves).
        from rich.progress import (
            Progress,
            SpinnerColumn,
            TextColumn,
            BarColumn,
            TaskProgressColumn,
            TimeElapsedColumn,
            TimeRemainingColumn,
            FileSizeColumn,
            TotalFileSizeColumn,
            MofNCompleteColumn,
            DownloadColumn,
            TransferSpeedColumn,
        )
        pc = Console(file=io.StringIO(), width=60, record=True,
                     legacy_windows=False, no_color=False)

        # (a) default columns, frozen clock: no speed/ETA under one sample.
        clock = [100.0]
        prog = Progress(console=pc, auto_refresh=False, get_time=lambda: clock[0])
        t1 = prog.add_task("Downloading", total=100)
        t2 = prog.add_task("Processing", total=200)
        with prog:
            prog.update(t1, completed=42)
            prog.update(t2, completed=137)

        # (b) rolling speed: samples (105, 42), (110, 42) -> 8.4 it/s ->
        # ETA ceil(16 / 8.4) = 2 -> "0:00:02".
        clock = [100.0]
        prog = Progress(console=pc, auto_refresh=False, get_time=lambda: clock[0])
        t1 = prog.add_task("Downloading", total=100)
        t2 = prog.add_task("Processing", total=200)
        with prog:
            clock[0] = 105.0
            prog.update(t1, completed=42)
            prog.update(t2, completed=137)
            clock[0] = 110.0
            prog.update(t1, completed=84)

        # (c) pulse: unstarted task (pulses until started) and total=None.
        clock = [0.0]
        prog = Progress(console=pc, auto_refresh=False, get_time=lambda: clock[0])
        t1 = prog.add_task("Waiting", total=None, start=False)
        t2 = prog.add_task("Started", total=50)
        with prog:
            prog.update(t2, completed=10)
            clock[0] = 3.5

        # (d) transfer columns: spinner + description + bar + percentage +
        # filesize + transfer speed + ETA (single sample -> "?" speed,
        # "-:--:--" ETA).
        clock = [0.0]
        prog = Progress(
            SpinnerColumn(),
            TextColumn("[progress.description]{task.description}"),
            BarColumn(),
            TaskProgressColumn(),
            FileSizeColumn(),
            TransferSpeedColumn(),
            TimeRemainingColumn(),
            console=pc,
            auto_refresh=False,
            get_time=lambda: clock[0],
        )
        t = prog.add_task("Downloading file", total=1500000)
        with prog:
            clock[0] = 60.0
            prog.update(t, completed=750000)

        # (e) remaining column types: str description column, elapsed, total
        # filesize, M-of-N, download, compact ETA with elapsed-when-finished;
        # expand=True. Task 2 finishes via advance (finished_time/speed set).
        clock = [0.0]
        prog = Progress(
            "{task.description}",
            TimeElapsedColumn(),
            TotalFileSizeColumn(),
            MofNCompleteColumn(),
            DownloadColumn(),
            TimeRemainingColumn(compact=True, elapsed_when_finished=True),
            expand=True,
            console=pc,
            auto_refresh=False,
            get_time=lambda: clock[0],
        )
        t1 = prog.add_task("Copy", total=2500000)
        t2 = prog.add_task("Done", total=8)
        with prog:
            clock[0] = 30.0
            prog.update(t1, completed=1250000)
            prog.advance(t2, 8)

        return pc.export_text()
    elif test_name == "progress_open":
        # Progress.open() / wrap_file() / refresh(): file tracking (task
        # advance on read, seek -> completed, module-level context managers
        # with DownloadColumn) + live-display session semantics on a record
        # console (no output until stop(), then the final frame; +1 newline
        # when force_terminal; none when disabled; ValueError without total).
        import os
        import tempfile
        from rich.progress import Progress as P, wrap_file as mwrap
        sink2 = io.StringIO()
        c = Console(file=sink2, width=60, record=True, legacy_windows=False)
        clock = [0.0]
        prog = P(console=c, auto_refresh=False, get_time=lambda: clock[0])
        data = b"hello world\nsecond line\n" * 5  # 120 bytes
        # (a) method wrap_file: full read, then render the task table.
        f = io.BytesIO(data)
        reader = prog.wrap_file(f, total=len(data))
        assert reader.read() == data
        c.print(prog)
        # (b) method open (rb): total from stat, partial read + seek.
        tmp = os.path.join(tempfile.gettempdir(), "richcpp_prog_oracle.txt")
        with open(tmp, "wb") as fh:
            fh.write(data)
        r2 = prog.open(tmp, mode="rb")
        assert r2.read(60) == data[:60]
        r2.seek(12)
        clock[0] = 1.0
        c.print(prog)
        r2.close()
        os.unlink(tmp)
        # (c) module-level wrap_file context manager (DownloadColumn);
        # the final frame renders at context exit.
        f3 = io.BytesIO(data)
        with mwrap(f3, total=len(data), console=c, auto_refresh=False,
                   get_time=lambda: clock[0]) as r3:
            assert r3.readline() == b"hello world\n"
            assert r3.read() == data[12:]
        # (d) live-display session on a forced-terminal record console:
        # start/refresh emit nothing; stop renders the final frame plus a
        # trailing newline (console.line()).
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=60, height=25, record=True,
                     legacy_windows=False, force_terminal=True, no_color=True)
        clock2 = [100.0]
        prog2 = P(console=c3, auto_refresh=False, get_time=lambda: clock2[0],
                  redirect_stdout=False, redirect_stderr=False)
        t = prog2.add_task("Reading", total=100)
        prog2.start()
        clock2[0] = 105.0
        prog2.advance(t, 40)
        prog2.refresh()
        clock2[0] = 110.0
        prog2.advance(t, 60)
        prog2.refresh()
        prog2.stop()
        # (e) disabled progress: no output at all.
        sink4 = io.StringIO()
        c4 = Console(file=sink4, width=60, record=True, legacy_windows=False)
        prog3 = P(console=c4, auto_refresh=False, get_time=lambda: clock2[0],
                  redirect_stdout=False, redirect_stderr=False, disable=True)
        prog3.start()
        prog3.stop()
        # (f) wrap_file without a total (and no task total) raises ValueError.
        try:
            prog.wrap_file(io.BytesIO(data))
            raise AssertionError("expected ValueError")
        except ValueError:
            pass
        # (g) transient progress on a non-dumb console: stop() erases the
        # frame region and restores the cursor (LiveRender.restore_cursor:
        # \r + ESC[1A ESC[2K per line) — control bytes are written because
        # Console.control is gated by the dumb guard only, not is_terminal.
        # (h) non-transient control on the same console shape: no restore
        # control. TERM is switched in-process (restored after).
        saved_term = os.environ.get("TERM")
        os.environ["TERM"] = "xterm-256color"
        try:
            sink5 = io.StringIO()
            c5 = Console(file=sink5, width=60, height=25, record=False,
                         legacy_windows=False, no_color=True)
            clock3 = [200.0]
            prog5 = P(console=c5, auto_refresh=False,
                      get_time=lambda: clock3[0],
                      redirect_stdout=False, redirect_stderr=False,
                      transient=True)
            t5 = prog5.add_task("Reading", total=100)
            prog5.start()
            clock3[0] = 210.0
            prog5.advance(t5, 50)
            prog5.stop()
            sink6 = io.StringIO()
            c6 = Console(file=sink6, width=60, height=25, record=False,
                         legacy_windows=False, no_color=True)
            prog6 = P(console=c6, auto_refresh=False,
                      get_time=lambda: clock3[0],
                      redirect_stdout=False, redirect_stderr=False)
            t6 = prog6.add_task("Reading", total=100)
            prog6.start()
            prog6.advance(t6, 50)
            prog6.stop()
            # (i)/(j) same shapes on a forced-terminal (interactive)
            # console: start hides the cursor and renders the initial
            # frame; stop re-renders in place via position_cursor, adds a
            # blank line (console.line), re-shows the cursor, and (i)
            # transient additionally restores the cursor.
            sink7 = io.StringIO()
            c7 = Console(file=sink7, width=60, height=25, record=False,
                         legacy_windows=False, no_color=True,
                         force_terminal=True)
            clock4 = [300.0]
            prog7 = P(console=c7, auto_refresh=False,
                      get_time=lambda: clock4[0],
                      redirect_stdout=False, redirect_stderr=False,
                      transient=True)
            t7 = prog7.add_task("Reading", total=100)
            prog7.start()
            clock4[0] = 310.0
            prog7.advance(t7, 50)
            prog7.stop()
            sink8 = io.StringIO()
            c8 = Console(file=sink8, width=60, height=25, record=False,
                         legacy_windows=False, no_color=True,
                         force_terminal=True)
            prog8 = P(console=c8, auto_refresh=False,
                      get_time=lambda: clock4[0],
                      redirect_stdout=False, redirect_stderr=False)
            t8 = prog8.add_task("Reading", total=100)
            prog8.start()
            prog8.advance(t8, 50)
            prog8.stop()
        finally:
            os.environ["TERM"] = saved_term
        # (k) text-mode reader (mode "r"): TextIOWrapper newline conversion
        # (\r\n, \r, \n -> \n); the task advances with RAW bytes (11, not
        # the 10 converted chars). Surface: name, NO mode (AttributeError),
        # isatty/readable/seekable/writable, fileno works.
        data_t = b"a\r\nb\rc\nd\re\n"
        tmp2 = os.path.join(tempfile.gettempdir(),
                            "richcpp_prog_text_oracle.txt")
        with open(tmp2, "wb") as fh:
            fh.write(data_t)
        rt = prog.open(tmp2, mode="r")
        assert rt.name == tmp2
        try:
            rt.mode
            raise AssertionError("expected AttributeError")
        except AttributeError:
            pass
        assert rt.isatty() is False
        assert rt.readable() is True and rt.seekable() is True
        assert rt.writable() is False
        assert isinstance(rt.fileno(), int)
        line_t = rt.readline()
        chunk_t = rt.read(5)
        rest_t = rt.read()
        rt.close()
        assert line_t == "a\n" and chunk_t == "b\nc\nd" and rest_t == "\ne\n"
        assert prog.tasks[2].completed == 11.0
        # (l) binary reader surface (mode "rb"): name/mode/fileno,
        # isatty/readable/seekable/writable, tell/seek (fd value itself is
        # not printed — it is environment-dependent).
        rb = prog.open(tmp2, mode="rb")
        assert rb.name == tmp2 and rb.mode == "rb"
        assert rb.isatty() is False
        assert rb.readable() is True and rb.seekable() is True
        assert rb.writable() is False
        assert isinstance(rb.fileno(), int)
        pos0 = rb.tell()
        rb.read(3)
        pos1 = rb.tell()
        rb.seek(2)
        pos2 = rb.tell()
        rb.close()
        os.unlink(tmp2)
        c.print(prog)
        out_kl = f"k:{line_t!r},{chunk_t!r},{rest_t!r};l:{pos0},{pos1},{pos2}"
        return (sink2.getvalue() + sink3.getvalue() + sink4.getvalue()
                + sink5.getvalue() + sink6.getvalue() + sink7.getvalue()
                + sink8.getvalue() + out_kl)
    elif test_name == "render_hooks":
        # Console render hooks: push_render_hook/pop_render_hook stack;
        # every print passes its renderable list through the hooks in push
        # order — replace, duplicate, and drop semantics; popping restores
        # the previous behavior. (Console/Text come from the module imports.)
        from rich.console import RenderHook

        sink = io.StringIO()
        c = Console(file=sink, width=60, record=True, legacy_windows=False,
                    no_color=True)

        class PrefixHook(RenderHook):
            def process_renderables(self, rs):
                out = []
                for r in rs:
                    out.append(Text("A>"))
                    out.append(r)
                return out

        class DupHook(RenderHook):
            def process_renderables(self, rs):
                return rs + rs

        class DropHook(RenderHook):
            def process_renderables(self, rs):
                return []

        c.print("plain")
        c.push_render_hook(PrefixHook())
        c.print("hello")
        c.push_render_hook(DupHook())
        c.print("dup")
        c.pop_render_hook()
        c.print("again")
        c.pop_render_hook()
        c.print("final")
        c.push_render_hook(DropHook())
        c.print("invisible")
        c.pop_render_hook()
        c.print("end")

        # log() routes its row through the hook snapshot too: the prefix
        # hook adds a line before the log row, the drop hook suppresses it
        # entirely. log_time/log_path off (deterministic, no caller frame).
        lc = Console(file=sink, width=60, record=True, legacy_windows=False,
                     no_color=True, log_time=False, log_path=False)
        lc.log("hooked log")
        lc.push_render_hook(PrefixHook())
        lc.log("prefixed log")
        lc.pop_render_hook()
        lc.push_render_hook(DropHook())
        lc.log("dropped log")
        lc.pop_render_hook()
        lc.log("plain log")
        return sink.getvalue()
    elif test_name == "env_size":
        # COLUMNS/LINES env vars are read at console construction when
        # width/height are not set (Python width=None / C++ width=0);
        # non-numeric values are ignored (str.isdigit). A non-dumb TERM is
        # required: on a dumb terminal Console.size short-circuits to 80x25.
        import os

        saved = {k: os.environ.get(k) for k in ("COLUMNS", "LINES", "TERM")}
        out = io.StringIO()
        try:
            os.environ["TERM"] = "xterm-256color"
            os.environ["COLUMNS"] = "42"
            os.environ["LINES"] = "12"
            c = Console(file=out, record=True, legacy_windows=False,
                        no_color=True)
            c.print(f"w={c.width} h={c.height}")
            c.rule("w42")
            os.environ["COLUMNS"] = "12x"  # non-numeric: ignored -> 80
            os.environ["LINES"] = "7"
            c2 = Console(file=out, height=12, record=True,
                         legacy_windows=False, no_color=True)
            c2.print(f"h={c2.height}")
            c2.rule("w80")
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v
        return out.getvalue()
    elif test_name == "console_live":
        # Console-managed live API: set_window_title (terminal-gated),
        # set_alt_screen/is_alt_screen via the screen() context,
        # update_screen/update_screen_lines with the NoAltScreen guard, and
        # the set_live/clear_live stack. (Console/Text/Live come from the
        # module imports.)
        from rich.errors import NoAltScreen

        sink = io.StringIO()
        c = Console(file=sink, width=60, record=True, legacy_windows=False,
                    no_color=True)
        # (a) set_window_title on a non-terminal console: False, no output.
        assert c.set_window_title("hello") is False
        # (b) update_screen / update_screen_lines outside alt screen raise
        #     NoAltScreen.
        try:
            c.update_screen(Text("x"))
            raise AssertionError("expected NoAltScreen")
        except NoAltScreen:
            pass
        try:
            c.update_screen_lines([[Segment("x")]])
            raise AssertionError("expected NoAltScreen")
        except NoAltScreen:
            pass
        # (c) forced terminal: set_window_title returns True (the
        #     ESC]0;title BEL bytes are swallowed by the dumb-terminal
        #     guard, so nothing is expected in the sink).
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, record=True, legacy_windows=False,
                     force_terminal=True, no_color=True)
        assert c2.set_window_title("Rich") is True
        # (d) screen() context: is_alt_screen toggles; update_screen writes
        #     a whole-screen ScreenUpdate at 0,0; update_screen_lines with an
        #     x/y offset. (Alt-screen enter/exit bytes are dumb-swallowed;
        #     the ScreenUpdate cursor-moves are not.)
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=20, height=5, record=True,
                     legacy_windows=False, force_terminal=True, no_color=True)
        assert not c3.is_alt_screen
        with c3.screen():
            assert c3.is_alt_screen
            c3.update_screen(Text("hi"))
            c3.update_screen_lines(
                c3.render_lines(Text("lo"), options=c3.options), 2, 1)
        assert not c3.is_alt_screen
        # (e) set_live / clear_live stack: first push is topmost, second is
        #     not; popping both.
        live1 = Live("", console=c)
        assert c.set_live(live1) is True
        live2 = Live("", console=c)
        assert c.set_live(live2) is False
        c.clear_live()
        c.clear_live()
        return sink.getvalue() + sink2.getvalue() + sink3.getvalue()
    elif test_name == "pager_basic":
        # Console.pager context: prints are diverted from the stream (and
        # not recorded) to the pager; a custom Pager receives the rendered
        # content at exit; the styles/links flags control stripping (no-op
        # for this no-color console). (Console/Text come from the module
        # imports.)
        from rich.pager import Pager

        sink = io.StringIO()
        c = Console(file=sink, width=40, record=True, legacy_windows=False,
                    no_color=True)

        class RecPager(Pager):
            def __init__(self):
                self.shown = []

            def show(self, content):
                self.shown.append(content)

        p1 = RecPager()
        with c.pager(pager=p1):
            c.print("page one")
            c.print("page two")
        p2 = RecPager()
        with c.pager(pager=p2, styles=True, links=True):
            c.print("kept")
        # The stream receives nothing; each pager gets one show; nothing is
        # recorded while paged.
        assert sink.getvalue() == ""
        assert len(p1.shown) == 1
        assert len(p2.shown) == 1
        assert c.export_text() == ""
        return "A>" + p1.shown[0] + "B>" + p2.shown[0]
    elif test_name == "spinner_registry":
        # Spinner registry: frame selection math (start_time fix on first
        # render -> frame 0; second render at a known delta), ctor speed,
        # attached text, deferred update(speed), custom frames/interval.
        # Spinner.render is exercised directly (console.get_time() is
        # wall-clock and not oracle-able).
        from rich.spinner import Spinner
        sink2 = io.StringIO()

        def show(sp, t):
            sink2.write(sp.render(t).plain + "\n")

        sp = Spinner("dots")
        sp.render(0.0)
        show(sp, 0.24)
        sp = Spinner("line")
        sp.render(0.0)
        show(sp, 0.39)
        sp = Spinner("dots12")
        sp.render(0.0)
        show(sp, 0.80)
        sp = Spinner("weather")
        sp.render(0.0)
        show(sp, 0.75)
        sp = Spinner("material")
        sp.render(0.0)
        show(sp, 1.68)
        sp = Spinner("point")
        sp.render(0.0)
        show(sp, 0.20)

        sp = Spinner("dots", speed=2.0)
        sp.render(0.0)
        show(sp, 0.24)

        sp = Spinner("line", text="loading...")
        sp.render(0.0)
        show(sp, 0.26)

        sp = Spinner("dots")
        sp.render(0.0)
        sp.update(speed=4.0)
        show(sp, 0.08)
        show(sp, 0.16)

        sp = Spinner("dots")
        sp.frames = ["a", "b", "c"]
        sp.interval = 100
        sp.render(0.0)
        show(sp, 0.1)
        show(sp, 0.2)

        return sink2.getvalue()
    elif test_name == "live_extras":
        # Non-interactive console: Live emits exactly ONE final frame on stop
        # (the render hook appends LiveRender to the stop-time print(Control()),
        # which carries no end of its own -> no trailing newline). transient /
        # screen (screen forces transient) emit nothing. set_alt_screen writes
        # no codes on a non-terminal, so screen=="" output.
        with Live("hello", console=c, auto_refresh=False):
            pass
        c.line()

        with Live("one", console=c, auto_refresh=False) as live:
            live.update("two")
        c.line()

        with Live("gone", console=c, auto_refresh=False, transient=True):
            pass
        c.line()

        with Live("screen", console=c, auto_refresh=False, screen=True):
            pass
        c.line()

        # vertical_overflow via the LiveRender renderable surface (deterministic
        # on a height=25 record console).
        from rich.live_render import LiveRender

        big = "\n".join(f"L{i:02d}" for i in range(30))
        c.print(LiveRender(big, vertical_overflow="crop"))
        c.line()
        c.print(LiveRender(big, vertical_overflow="ellipsis"))
        c.line()
        c.print(LiveRender(big, vertical_overflow="visible"))
        c.line()
        c.print(LiveRender(Text("short"), vertical_overflow="crop"))
        c.line()

        # get_renderable callable (same final-frame path as update())
        state = {"v": "first"}
        with Live(console=c, auto_refresh=False, get_renderable=lambda: state["v"]):
            pass
        state["v"] = "second"
        with Live(console=c, auto_refresh=False, get_renderable=lambda: state["v"]):
            pass
        c.line()
        return c.export_text()
    elif test_name == "pretty_sgr":
        # Raw SGR stream: Pretty's ReprHighlighter coloring — repr.brace bold,
        # repr.number bold+cyan, repr.str green, repr.bool_true/false
        # italic+bright, repr.none italic+magenta, "..." ellipsis yellow,
        # repr.indent green dim guides.
        from rich.pretty import Pretty

        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False,
                     legacy_windows=False)
        c2.print((1, "two", True, None))
        c2.print({"a": 1, "b": 2})
        c2.print(list(range(12, 27)))
        c2.print(Pretty([1, 2, 3, 4, 5, 6], max_length=3))
        c2.print(Pretty([("a" * 8, 1), ("b" * 8, 2)], indent_guides=True))
        c2.print((0.25, -2.5e3, "end"))
        c2.print(Pretty({"k": {"deep": [0.25, None]}}, expand_all=True))
        return sink2.getvalue()
    elif test_name == "syntax_extras":
        # Raw SGR stream: pygments engine (69 generated lexers + native JSON)
        # with generated themes, truecolor token styles, blended line-number
        # styles, and the full option surface (word_wrap, tab_size,
        # line_range, highlight_lines, code_width, indent_guides, dedent,
        # background_color, unknown-lexer fallback).

        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, height=25, force_terminal=True,
                     color_system="truecolor", no_color=False,
                     legacy_windows=False)
        py = ("def f(x):\n"
              '    """doc."""\n'
              "    return x + 1\n")
        c2.print(Syntax(py, "python"))
        c2.print(Syntax("const x = 42;\n// c\nconsole.log(x);\n", "javascript"))
        c2.print(Syntax('{"a": [1, 2.5, true, null], "b": "s"}\n', "json"))
        c2.print(Syntax("#!/bin/bash\necho hi\nexport P=1\n", "bash"))
        c2.print(Syntax("SELECT id, name FROM t WHERE id = 5;\n", "sql"))
        c2.print(Syntax("func main() {\n\tfmt.Println(1)\n}\n", "go"))
        c2.print(Syntax("fn main() {\n    let x = 1;\n}\n", "rust"))
        c2.print(Syntax("-- c\nlocal x = 1\nprint(x)\n", "lua"))
        c2.print(Syntax("cmake_minimum_required(VERSION 3.0)\nadd_executable(a m.c)\n", "cmake"))
        c2.print(Syntax("# T\n\nsome **b**\n", "markdown"))
        c2.print(Syntax("[sec]\nkey = value\n", "ini"))
        c2.print(Syntax("# t\n[table]\nx = 1\n", "toml"))
        c2.print(Syntax("\\section{T}\nSome $x^2$ math.\n", "tex"))
        for theme in ("monokai", "dracula", "solarized-dark",
                      "github-dark", "nord", "tango"):
            c2.print(Syntax(py, "python", theme=theme))
        c2.print(Syntax(py, "python", line_numbers=True, start_line=10,
                        highlight_lines={12}))
        c2.print(Syntax("int main() { return very_long_line_value + another + third;\n}\n",
                        "cpp", word_wrap=True))
        c2.print(Syntax("func main() {\n\tfmt.Println(1)\n}\n", "go", tab_size=8))
        c2.print(Syntax(py, "python", line_range=(2, 4)))
        c2.print(Syntax(py, "python", code_width=30))
        c2.print(Syntax(py, "python", indent_guides=True))
        c2.print(Syntax("    a = 1\n    b = 2\n\n    c = 3\n", "python", dedent=True))
        c2.print(Syntax(py, "python", background_color="#1e2e3e"))
        c2.print(Syntax("hello world\n", "nosuchlexer"))
        return sink2.getvalue()
    elif test_name == "number_extras":
        # rich.filesize.decimal (SI), _to_str with the IEC list (binary),
        # and pick_unit_and_suffix — all deterministic string output,
        # including digit grouping, precision/separator variants, and the
        # int64-edge sizes where the break unit exceeds int64 (10^21).
        from rich.filesize import decimal, _to_str, pick_unit_and_suffix
        IEC = ("KiB", "MiB", "GiB", "TiB", "PiB", "EiB", "ZiB", "YiB")
        out = []
        for s in [0, 1, 2, 999, 1000, 1024, 9999, 10000, 123456, 30000,
                  999999999, 10**9, 10**9 + 123456789, 10**12, 10**15,
                  10**18, 10**18 + 123456, 2560 * 1000, 750 * 1000 * 1000,
                  123456789012345, 9223372036854775807]:
            out.append(decimal(s))
        for s in [30000, 1234567, 12345678901, 999999999999999999,
                  9223372036854775807]:
            out.append(decimal(s, precision=0))
            out.append(decimal(s, precision=2, separator=""))
            out.append(decimal(s, precision=3, separator="  "))
        for s in [0, 1, 2, 1023, 1024, 1536, 1048576, 1234567890,
                  999999999999999999, 9223372036854775807]:
            out.append(_to_str(s, IEC, 1024))
        out.append(_to_str(1234567, IEC, 1024, precision=2, separator=""))
        out.append(_to_str(999999999999999999, IEC, 1024, precision=0))
        suf = ["", "kB", "MB", "GB", "TB", "PB", "EB"]
        for s in [0, 1, 999, 1000, 1001, 1000000, 1000005, 1000000000,
                  1000000000001, 10**18]:
            unit, suffix = pick_unit_and_suffix(s, suf, 1000)
            out.append(f"{unit} {suffix}")
        return "\n".join(out) + "\n"
    elif test_name == "markup_escape":
        # rich.markup.escape — escapes tag-like bracket groups (first char
        # a-z/#//@, closed before any '['), doubling backslash runs that
        # directly precede them; bare '[]' and uppercase tags are left.
        from rich.markup import escape
        samples = ["[bold]text[/]", "a [b] c", "nested [x] [y] z]", "[]",
                   "[]]", "[/]", "\\[already", "no brackets", "[a/b/c]",
                   "mix [ok] [bad] and [x]", "[ABC]", "[#tag]", "[@x]",
                   "[123]", "a*[b] c", "**[x]", "[/x] y[/z]", "\\[/]",
                   "\\\\[/]", "[a[b]", "[ab]cd]", "end\\"]
        return "".join(escape(s) + "\n" for s in samples)
    elif test_name == "prompt_basic":
        import builtins
        from rich.prompt import Prompt, IntPrompt, FloatPrompt, Confirm
        # Scripted responses for the builtins.input() calls (Console.input
        # uses input() when stream=None). The C++ side receives the same
        # lines via piped stdin (verify_oracle.py STDIN_SCRIPTS) plus the
        # password line.
        script = iter(["nope", "Orange", "pear", "", "a", "x", "42", "",
                       "", "3.1415", "", "Y", "maybe", "n", "collie"])

        def fake_input():
            try:
                return next(script)
            except StopIteration:
                raise EOFError

        builtins.input = fake_input
        fruit = Prompt.ask("Pick a fruit", console=c,
                           choices=["apple", "orange", "pear"])
        c.print("fruit=" + fruit)
        user = Prompt.ask("User", console=c, default="anon")
        c.print("user=" + user)
        nick = Prompt.ask("Nick", console=c, choices=["a", "b"],
                          show_choices=False)
        c.print("nick=" + nick)
        age = IntPrompt.ask("Age", console=c)
        c.print("age=" + str(age))
        count = IntPrompt.ask("Count", console=c, default=5)
        c.print("count=" + str(count))
        temp = FloatPrompt.ask("Temp", console=c, default=0.1)
        c.print("temp=" + str(temp))
        pi = FloatPrompt.ask("Pi", console=c)
        c.print("pi=" + str(pi))
        cont = Confirm.ask("Continue?", console=c, default=True)
        c.print("cont=" + str(cont))
        delete = Confirm.ask("Delete?", console=c)
        c.print("del=" + str(delete))
        again = Confirm.ask("Again?", console=c)
        c.print("again=" + str(again))
        dog = Prompt.ask("Dog", console=c,
                         choices=["Border Terrier", "Collie"],
                         case_sensitive=False)
        c.print("dog=" + dog)
        # Password: getpass bypasses builtins.input; with a replaced
        # sys.stdin it falls back to sys.stdin.readline() (no echo).
        sys.stdin = io.StringIO("hunter2\n")
        secret = Prompt.ask("Secret", console=c, password=True)
        c.print("secret=" + secret)
        return c.export_text()
    elif test_name == "group_basic":
        # rich.console.Group — a composite renderable: renders each child
        # with the console options (vertical stack); fit only changes the
        # measurement (reduce_min of children vs full available width).
        from rich.console import Group
        tbl = Table("H1", "H2")
        tbl.add_row("x", "y")
        c.print(Group(
            Text.from_markup("[red]alpha[/red] beta gamma"),
            Panel(Text("boxed content"), title="Box", width=20),
            tbl,
        ))
        # fit only affects measurement, not rendering.
        c.print(Group(Text("short one"), Text("short two"), fit=False))
        # The measurement difference is observable through Columns: the
        # fit=False group measures the full available width, so it takes
        # its own row.
        c.print(Columns(
            [
                Group(Text("pack one"), Text("pack two")),
                Group(Text("row two"), Text("row three")),
                Group(Text("wide one"), Text("wide two"), fit=False),
            ],
            padding=(0, 2),
        ))
        return c.export_text()
    elif test_name == "no_color_env":
        # NO_COLOR env vs explicit no_color option (rich.console L725-728):
        # self.no_color = no_color if no_color is not None
        #                 else self._environ.get("NO_COLOR", "") != ""
        # — an empty NO_COLOR keeps color ON; an explicit option always wins.
        # An explicit 256-color system + force_terminal makes the SGR
        # deterministic on any host.
        import os
        saved = os.environ.get("NO_COLOR")

        def emit(no_color_kw=None):
            s = io.StringIO()
            kw = {}
            if no_color_kw is not None:
                kw["no_color"] = no_color_kw
            cc = Console(file=s, width=20, force_terminal=True,
                         color_system="256", legacy_windows=False, **kw)
            cc.print("[color(196)]a[/]")
            return s.getvalue()

        out = ""
        try:
            os.environ["NO_COLOR"] = "1"
            out += "a:" + emit()  # env set -> plain
            del os.environ["NO_COLOR"]
            out += "b:" + emit()  # env unset -> SGR
            os.environ["NO_COLOR"] = ""
            out += "c:" + emit()  # empty env -> SGR ("" != "" is False)
            out += "e:" + emit(no_color_kw=False)  # explicit False wins
            del os.environ["NO_COLOR"]
            out += "d:" + emit(no_color_kw=True)  # explicit True wins
        finally:
            if saved is None:
                os.environ.pop("NO_COLOR", None)
            else:
                os.environ["NO_COLOR"] = saved
        return out
    elif test_name == "console_extras":
        # Console convenience extras + the top-level rich module API + the
        # Styled renderable:
        # (a) print_json — JSON renderable on the console (indent=2);
        # (b) line(count) — count newlines (NewLine, no end appended);
        # (c) out() — no markup, no wrap, no crop, multi-arg sep join;
        # (d) status() on a non-interactive console renders nothing
        #     (Status = transient Live, which never emits a frame there);
        # (e) save_text — record buffer to a temp file, then cleared
        #     (clear=True default);
        # (f) Styled — base + segment style, newlines stay plain, on a
        #     forced 256-color terminal (explicit no_color=False so the
        #     harness NO_COLOR env cannot interfere);
        # (g) rich.reconfigure/print/print_json — global console on real
        #     stdout: the bytes land BEFORE the returned string, exactly
        #     like the C++ side (both write to their process stdout).
        import os
        import tempfile

        from rich.styled import Styled

        out = io.StringIO()
        c = Console(file=out, width=60, record=True, legacy_windows=False,
                    no_color=True)
        c.print_json('{"a": 1, "b": [true, null, "x"], "c": {"d": "e"}}')
        c.line(2)
        c.out("[bold]literal[/bold] " + "z" * 70)
        c.out("a", "b")
        with c.status("working"):
            c.print("inside status")
        tmp = os.path.join(tempfile.gettempdir(), "richcpp_console_extras.txt")
        c.save_text(tmp)
        saved = open(tmp, "r", encoding="utf-8").read()
        os.unlink(tmp)
        cleared = len(c.export_text(clear=False)) == 0
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, force_terminal=True,
                     color_system="256", no_color=False,
                     legacy_windows=False)
        c2.print(Styled("hello", "red"))
        c2.print(Styled("a\nb", "red"))
        c2.print(Styled("[bold]a[/]b", "red"))
        import rich
        # Byte-exact oracle: skip the platform \n -> \r\n translation of
        # sys.stdout (the C++ side captures the global console's bytes
        # without newline translation).
        sys.stdout.reconfigure(newline="")
        rich.reconfigure(width=40, legacy_windows=False, no_color=True)
        rich.print("global console", "multi arg")
        rich.print("wrap test " + "w" * 33)
        rich.print_json('{"k": [1, 2]}')
        return (out.getvalue() + "S" + sink2.getvalue()
                + f"cleared={cleared} saved_len={len(saved)}")
    elif test_name == "align_extras":
        # Align style/vertical/height/pad/width + VerticalCenter: raw SGR
        # bytes on a forced 256-color terminal (explicit height so the
        # dumb-terminal size shortcut cannot clobber the width).
        from rich.align import VerticalCenter
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=20, height=25, force_terminal=True,
                     color_system="256", no_color=False, legacy_windows=False)
        c3.print(Align("hello", "left", style="red"))
        c3.print(Align(Text("a\nb", style="bold"), "center", style="red"))
        c3.print(Align("hi", "center", pad=False))
        c3.print(Align("x", "left", vertical="top", height=3))
        c3.print(Align("x", "left", vertical="middle", height=3))
        c3.print(Align("x", "left", vertical="middle", height=4))
        c3.print(Align("x", "left", vertical="top", height=4, width=10))
        c3.print(Align("y", "left", vertical="bottom", height=3))
        c3.print(Align("z", "right", style="cyan"))
        c3.print(VerticalCenter("mid", style="yellow"))
        return sink3.getvalue()
    elif test_name == "emoji_renderable":
        # Emoji renderable (glyph + variant selectors + style SGR) and the
        # NoEmoji exception message.
        from rich.emoji import Emoji, NoEmoji
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=20, height=25, force_terminal=True,
                     color_system="256", no_color=False, legacy_windows=False)
        c3.print(Emoji("smile"))
        c3.print(Emoji("smile", style="bold"))
        c3.print(Emoji("smile", style="bold", variant="text"))
        c3.print(Emoji("smile", variant="emoji"))
        c3.print(Emoji("rotating_light"))
        try:
            Emoji("nope")
            c3.out("no-error", highlight=False)
        except NoEmoji as e:
            # out(highlight=False): no markup, no auto-highlight — the message
            # bytes are plain on both sides.
            c3.out("err:" + str(e), highlight=False)
        return sink3.getvalue()
    elif test_name == "scope_log":
        # render_scope panel (dunder-last sort, key styles, value pretty) +
        # Console.log(log_locals=True): scope appended in the message column.
        from rich.scope import render_scope
        from datetime import datetime
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=40, legacy_windows=False)
        c3.print(render_scope({"b": 2, "a": "x", "__dunder__": 1}, title="[i]locals"))
        c3.print(render_scope({"key with space": [1, 2, 3], "z": None}))
        sink4 = io.StringIO()
        c4 = Console(file=sink4, width=60, legacy_windows=False,
                     get_datetime=lambda: datetime(2026, 7, 22, 21, 53, 33),
                     log_path=False)
        def _local_frame(alpha, beta):
            c4.log("hello world", log_locals=True)
        _local_frame(1, "abc")
        def _local_frame2(gamma):
            c4.log("again", log_locals=True)
        _local_frame2({"k": "v"})
        return sink3.getvalue() + "L" + sink4.getvalue()
    elif test_name == "print_opts":
        # rich.print with explicit sep/end (global console; the bytes land on
        # process stdout before the returned marker, like the C++ side).
        import rich
        sys.stdout.reconfigure(newline="")
        rich.reconfigure(width=40, legacy_windows=False, no_color=True)
        rich.print("a", "b", sep="-", end="!")
        rich.print("x", "y", sep="", end="")
        rich.print("p", "q", sep=" ", end="")
        rich.print()
        rich.print("solo", end="?")
        return "P"
    elif test_name == "live_tty":
        # Live real-TTY bytes (auto_refresh=False, explicit refresh): start /
        # update / stop sequences incl. transient restore, alt screen, and
        # multi-line + vertical overflow at height 5. TERM must not be dumb
        # (the suite runs with TERM=dumb) or is_interactive is False — set it
        # around the Console constructions and restore in finally.
        import os
        saved_term = os.environ.get("TERM")
        os.environ["TERM"] = "xterm-256color"
        try:
            def session(renderable="hello", **kw):
                sink5 = io.StringIO()
                c5 = Console(file=sink5, width=20, height=5, force_terminal=True,
                             color_system="256", no_color=False,
                             legacy_windows=False)
                body = kw.pop("body")
                with Live(renderable, console=c5, auto_refresh=False, **kw) as live:
                    body(live)
                return sink5.getvalue()
            out = io.StringIO()
            out.write(session(body=lambda live: live.update("world", refresh=True)))
            out.write("|")
            out.write(session(transient=True, body=lambda live: None))
            out.write("|")
            out.write(session(screen=True,
                              body=lambda live: live.update("world", refresh=True)))
            out.write("|")
            big = "\n".join(f"L{i}" for i in range(8))
            out.write(session(big, vertical_overflow="crop", body=lambda live: None))
            out.write("|")
            out.write(session(big, vertical_overflow="ellipsis",
                              body=lambda live: None))
            return out.getvalue()
        finally:
            if saved_term is None:
                os.environ.pop("TERM", None)
            else:
                os.environ["TERM"] = saved_term
    elif test_name == "parity_extras":
        # Gap-parity batch: bar.Bar, box substitution (legacy/ascii),
        # ANSI syntax themes, named exception messages, cells split_text/
        # set_cell_size, ColorSystem.WINDOWS downgrade, markup base style
        # and emoji default variant.
        from rich.bar import Bar
        from rich.cells import set_cell_size, split_text
        from rich.color import ColorParseError
        from rich.console import ColorSystem
        from rich.errors import (
            MarkupError,
            MissingStyle,
            NoAltScreen,
            StyleSyntaxError,
        )

        out = io.StringIO()
        w = out.write
        # (1) Bar renders (no_color: block glyphs only)
        sink = io.StringIO()
        c = Console(file=sink, width=40, record=True, legacy_windows=False,
                    no_color=True)
        c.print(Bar(10, 3, 7, width=20))
        c.print(Bar(4, 1, 3, width=17))
        c.print(Bar(10, 9, 2, width=12))
        c.print(Bar(10, 2, 8, width=20, color="red", bgcolor="blue"))
        w(sink.getvalue())
        w("===\n")
        # (2) Bar color parse error message
        try:
            Bar(10, 0, 5, color="notacolor")
            raise AssertionError("expected ColorParseError")
        except ColorParseError as e:
            w(str(e) + "\n")
        # (3) box substitution: legacy windows + ascii_only consoles
        # Python ConsoleOptions.ascii_only = not encoding.startswith("utf");
        # force it via a cp1252 file wrapper.
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=30, height=25, record=True,
                     legacy_windows=True, force_terminal=True)
        c2.print(Panel("rounded", box=box.ROUNDED, width=16, title="L"))
        c2.print(Panel("heavy", box=box.HEAVY_HEAD, width=16))
        c2.print(Panel("sh", box=box.SIMPLE_HEAVY, width=16))
        c2.print(Panel("mh", box=box.MINIMAL_HEAVY_HEAD, width=16))
        c3buf = io.BytesIO()
        c3file = io.TextIOWrapper(c3buf, encoding="cp1252", newline="")
        c3 = Console(file=c3file, width=30, height=25, record=True,
                     force_terminal=True)
        c3.print(Panel("heavy2", box=box.HEAVY, width=16))
        c3.print(Panel("ascii keeps", box=box.ASCII, width=16))
        t3 = Table(box=box.HEAVY_HEAD, width=16)
        t3.add_column("A")
        t3.add_row("1")
        c3.print(t3)
        c3file.flush()
        w(sink2.getvalue())
        w(c3buf.getvalue().decode("cp1252"))
        w("===\n")
        # (4) ANSI dark syntax theme (no background)
        sink3 = io.StringIO()
        c4 = Console(file=sink3, width=40, record=True, legacy_windows=False,
                     no_color=True)
        c4.print(Syntax("def f(x):\n    return x + 1", "python",
                        theme="ansi_dark"))
        w(sink3.getvalue())
        w("===\n")
        # (5) named exception messages
        try:
            render_markup("[/x]")
            raise AssertionError("expected MarkupError")
        except MarkupError as e:
            w(str(e) + "\n")
        try:
            render_markup("[red]hi[/green]")
            raise AssertionError("expected MarkupError")
        except MarkupError as e:
            w(str(e) + "\n")
        try:
            render_markup("[/]")
            raise AssertionError("expected MarkupError")
        except MarkupError as e:
            w(str(e) + "\n")
        try:
            Style.parse("on")
            raise AssertionError("expected StyleSyntaxError")
        except StyleSyntaxError as e:
            w(str(e) + "\n")
        try:
            Style.parse("on nopecolor")
            raise AssertionError("expected StyleSyntaxError")
        except StyleSyntaxError as e:
            w(str(e) + "\n")
        try:
            c4.get_style("nope_style_name")
            raise AssertionError("expected MissingStyle")
        except MissingStyle as e:
            w(str(e) + "\n")
        try:
            c.update_screen(Text("x"))
            raise AssertionError("expected NoAltScreen")
        except NoAltScreen as e:
            w(str(e) + "\n")
        w("===\n")
        # (6) cells functions on CJK/emoji
        w(repr(set_cell_size("a中b", 3)) + "\n")
        w(repr(set_cell_size("a中b", 2)) + "\n")
        a, b = split_text("a中b", 1)
        w(repr(a) + "|" + repr(b) + "\n")
        a, b = split_text("a中b", 2)
        w(repr(a) + "|" + repr(b) + "\n")
        a, b = split_text("abcde", 2)
        w(repr(a) + "|" + repr(b) + "\n")
        a, b = split_text("😀a", 1)
        w(repr(a) + "|" + repr(b) + "\n")
        w(repr(set_cell_size("😀a", 2)) + "\n")
        w("===\n")
        # (7) WINDOWS color system: downgrade + SGR
        sink4 = io.StringIO()
        c5 = Console(file=sink4, width=20, record=True, force_terminal=True,
                     color_system="windows")
        c5.print(Text("x", style="rgb(204,51,0)"))
        c5.print(Text("y", style="on #00ff00"))
        w(sink4.getvalue())
        w("===\n")
        # (8) markup base style + emoji default variant
        sink5 = io.StringIO()
        c6 = Console(file=sink5, width=20, record=True, force_terminal=True,
                     color_system="standard")
        c6.print("[bold]hi [red]x[/red][/bold]", style="underline",
                 emoji=False)
        w(sink5.getvalue())
        w(render_markup("hi :smile:", emoji_variant="text").plain + "\n")
        w(render_markup("hi :smile:", emoji_variant="emoji").plain + "\n")
        w(str(ColorSystem.STANDARD.value) + "|" +
          str(ColorSystem.WINDOWS.value) + "\n")
        return out.getvalue()
    elif test_name == "parity_api2":
        # Parity-audit API surface: Style.parse link/none, markup
        # link=/strike/strict tag words, SegmentLines, Layout
        # add_split/children, parse_rgb_hex.

        out = io.StringIO()
        w = out.write

        def err(f):
            try:
                f()
                return "<no error>"
            except Exception as e:
                return f"{type(e).__name__}: {e}"

        def msg(f):
            try:
                f()
                return "<no error>"
            except Exception as e:
                return str(e)

        # (1) Style.parse: link + whole-definition none
        w(repr(Style.parse("link https://a.b/path?q=1")))
        w("\n")
        w(repr(Style.parse("none")))
        w("\n")
        w(repr(Style.parse("bold link https://x")))
        w("\n")
        w(err(lambda: Style.parse("link")))
        w("\n")
        w(err(lambda: Style.parse("red none")))
        w("\n")
        w("===\n")
        # (2) markup: link= and strike; invalid span styles silently null
        # (Python resolves span styles via get_style(style,
        # default=Style.null())); unmatched close tags raise MarkupError.
        sink = io.StringIO()
        c = Console(file=sink, width=60, legacy_windows=False, no_color=True)
        c.print("[link=https://a.b]site[/link] [strike]gone[/strike]")
        w(sink.getvalue())
        sink2 = io.StringIO()
        c2 = Console(file=sink2, width=60, legacy_windows=False, no_color=True)
        c2.print("[bold nopecolor]x[/bold nopecolor] [nopecolor]hi[/nopecolor] "
                 "[link]k[/link] [none]z[/none]")
        w(sink2.getvalue())
        w(err(lambda: render_markup("hi[/italic]")))
        w("\n")
        w("===\n")
        # (3) SegmentLines (print appends no end for non-text renderables)
        sink3 = io.StringIO()
        c3 = Console(file=sink3, width=20, legacy_windows=False, no_color=True)
        c3.print(SegmentLines([[Segment("ab", Style(bold=True)), Segment("cd")]],
                              new_lines=False))
        c3.print(SegmentLines([[Segment("xy", Style(bold=True))],
                               [Segment("zw")]], new_lines=True))
        w(sink3.getvalue())
        w("===\n")
        # (4) Layout: split_row + add_split + visible children
        root = Layout()
        left = Layout(Text("L"), name="left", size=20)
        right = Layout(Text("R"), name="right")
        root.split_row(left, right)
        extra = Layout(Text("E"), name="extra")
        root.add_split(extra)
        w(repr([ch.name for ch in root.children]))
        w("\n")
        sink4 = io.StringIO()
        c4 = Console(file=sink4, width=60, height=5, legacy_windows=False,
                     no_color=True)
        c4.print(root)
        w(sink4.getvalue())
        w("===\n")
        # (5) parse_rgb_hex (message-only errors: C++ exception types differ)
        w(repr(parse_rgb_hex("ff8000")))
        w("\n")
        w(msg(lambda: parse_rgb_hex("zz1100")))
        w("\n")
        w(msg(lambda: parse_rgb_hex("ff800")))
        w("\n")
        return out.getvalue()
    return c.export_text()

def main():
    if len(sys.argv) < 2:
        print("Usage: python oracle_gen.py <test_name>")
        sys.exit(1)
    test_name = sys.argv[1]
    output = generate_python_oracle(test_name)
    sys.stdout.buffer.write(output.encode("utf-8"))

if __name__ == "__main__":
    main()
