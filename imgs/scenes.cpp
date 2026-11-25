// C++ counterpart of the rich/imgs/* screenshots. Each scene renders the
// exact terminal content of one image (transcribed from the PNG/GIF) into a
// fixed-width rich-cpp Console, then dumps the styled cell grid as JSON for
// the Python/PIL rasterizer (build/imggen/render.py + gif.py).
//
// Usage:
//   rich_imgs <scene> [--width N] [--frames N] <out.json>
//
// Terminal scenes (rendered with rich-cpp renderables):
//   print      imgs/print.png        "Formatted Output" panel + movie budgets table
//   hello      imgs/hello_world.png  Claude Code setup screen
//   will       imgs/where_there_is_a_will.png  bash session (git branch)
//   log        imgs/log.png          five plain detector log lines
//   inspect    imgs/inspect.png      llama.cu training session
//   syntax     imgs/syntax.png       C# Program.cs with VS-style highlighting
//   traceback  imgs/traceback.png    pickle UnpicklingError traceback
//   repl       imgs/repl.png         IPython getrefcount session
//   tree       imgs/tree.png         site tree (directories/files)
//   columns    imgs/columns.png      git status two-column M a.txt..z.txt
//   progress   imgs/progress.png     two-task progress frame
//   spinners   imgs/spinners.gif     every registered spinner, N frames
//   status     imgs/status.gif       "Loading unicorns" spinner, N frames
#include <rich_core.h>
#include <Svg.h>
#include <Status.h>
#include <panel/Panel.h>
#include <panel/Table.h>
#include <panel/Tree.h>
#include <progress/Progress.h>
#include <Text.h>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "img_capture.h"

namespace {

// Render `render` into a fresh fixed-width console and capture the frame.
rich_imgs::Frame capture_scene(size_t width,
                               const std::function<void(rich::Console&)>& render,
                               int duration_ms = 100) {
    static std::ostringstream sink;
    rich::ConsoleOptions opts;
    opts.width = width;
    opts.record = true;  // needed for capture (recorded_segments)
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
            if (f.cells[(f.height - 1) * f.width + x].utf8 != " ") blank = false;
        if (blank) {
            f.cells.erase(f.cells.begin() + (f.height - 1) * f.width, f.cells.end());
            --f.height;
        }
    }
    return f;
}

// Stack two same-width frames vertically (progress.png = two one-task frames).
rich_imgs::Frame join_frames(const rich_imgs::Frame& a, const rich_imgs::Frame& b) {
    rich_imgs::Frame f;
    f.width = a.width;
    f.height = a.height + b.height;
    f.duration_ms = a.duration_ms;
    f.cells = a.cells;
    f.cells.insert(f.cells.end(), b.cells.begin(), b.cells.end());
    return f;
}

// ── plain markup scenes ─────────────────────────────────────────────────────

void scene_print(rich::Console& con) {
    // Panel "Formatted Output" (square box) + rounded cyan movie-budget table.
    auto body = rich::text::Text::from_markup(
        "[bold]Rich[/bold] supports [bold]bold[/bold], [italic]italic[/italic], "
        "[underline]underline[/underline],\n"
        "[strike]strikethrough[/strike], [reverse]reverse[/reverse], and "
        "[bold red]styles[/bold red] [bold green]can[/bold green] "
        "[bold yellow]be[/bold yellow] [bold blue]mixed![/bold blue]");
    rich::panel::PanelOptions po;
    po.title = "Formatted Output";
    po.box = rich::box::SQUARE;
    con.print(rich::AnyRenderable(
        rich::panel::Panel(rich::AnyRenderable(std::move(body)), po)));
    con.line();

    rich::table::Table t;
    t.add_column(rich::table::ColumnOptions{
        .header = "Date", .style = "green", .no_wrap = true});
    t.add_column(rich::table::ColumnOptions{.header = "Title", .style = "cyan"});
    t.add_column(rich::table::ColumnOptions{
        .header = "Production Budget", .justify = rich::table::Justify::Right,
        .style = "magenta"});
    t.add_row({"Dec 20, 2019", "Star Wars: The Rise of Skywalker", "$275,000,000"});
    t.add_row({"May 2, 2008", "Iron Man", "$140,000,000"});
    t.add_row({"Nov 15, 2019", "Ford v Ferrari", "$97,600,000"});
    auto& o = t.options();
    o.box = rich::box::ROUNDED;
    o.border_style = "cyan";
    con.print(rich::AnyRenderable(std::move(t)));
}

void scene_hello(rich::Console& con) {
    // Claude Code (research preview) setup screen.
    con.print("[green]>[/green] claude");
    con.line();
    con.print("[grey37]Claude Code (research preview)[/grey37]");
    con.print("Welcome back, lets finish up your setup");
    con.line();
    con.print("[bold]Choose text style for Claude:[/bold]");
    con.print("[green]\xe2\x9d\xaf[/green] [green]Colorblind-friendly[/green] "
              "[grey37](recommended for accessibility)[/grey37]");
    con.print("[grey37]  Default[/grey37]");
    con.line();
    con.print("[grey37]\xe2\x80\xba Use [cyan]\xe2\x86\x91[/cyan]"
              "[grey37]/[/grey37][cyan]\xe2\x86\x93[/cyan] to navigate, "
              "[cyan]Enter[/cyan] to select[/grey37]");
}

void scene_will(rich::Console& con) {
    const std::string prompt =
        "[bold green]danial@danial-Precision-3541[/bold green]:";
    con.print(prompt + "[bold blue]~[/bold blue]$ cd custom_ros2_workspace/");
    con.print(prompt +
              "[bold blue]~/custom_ros2_workspace[/bold blue]$ git branch");
    con.print("[bold green]* main[/bold green]");
    con.print(prompt + "[bold blue]~/custom_ros2_workspace[/bold blue]$ \xe2\x96\x88");
}

void scene_log(rich::Console& con) {
    con.out("2024-04-18 10:25:01,840 [src.detect:61] "
            "{'model': 'base', 'crop': True, 'nms': True}");
    con.out("2024-04-18 10:25:01,840 [src.detect:62] "
            "{'input': './sample/crop.jpg', 'output': './output/crop/'}");
    con.out("2024-04-18 10:25:04,115 [src.detect:70] {'0': 'plate', 'count': 4}");
    con.out("2024-04-18 10:25:04,115 [src.detect:72] {'time': 2.27}");
    con.out("2024-04-18 10:25:04,116 [src.detect:73] {'fps': 0.44}");
}

void scene_inspect(rich::Console& con) {
    const std::string prompt =
        "[bright_green]s@sam-desktop[/bright_green]:"
        "[bright_blue]~/src/llama.cu[/bright_blue]$";
    con.print(prompt + " python3 train.py");
    con.out("Building model...");
    con.out("vocab_size: 32000, max_seq_len: 2048, dim: 512, n_layers: 8, "
            "n_heads: 8, n_kv_heads: 8");
    con.out("Total parameters: 48,154,112");
    con.out("Loading weights from weights/stories15M.bin...");
    con.out("Loaded 153 weights successfully");
    con.out("Allocating activations...");
    con.out("Allocating AdamW optimizer states...");
    con.out("Initializing DataLoader from data/tinyshakespeare.bin...");
    con.out("Loaded 83,576 tokens");
    con.out("Starting training (10 epochs, lr=0.000300, batch_size=8)...");
    // {epoch, step, loss, ms, tok/s} — verbatim from the source image.
    const std::vector<std::array<double, 5>> steps = {
        {1, 0, 8.1691, 48.0, 341670},  {1, 1, 4.8624, 13.7, 1198539},
        {1, 2, 4.0957, 13.6, 1208940}, {1, 3, 4.1539, 13.5, 1215443},
        {1, 4, 3.7381, 13.5, 1218525}, {2, 5, 3.6335, 13.6, 1212871},
        {2, 6, 3.5152, 13.5, 1221774}, {2, 7, 3.3276, 13.5, 1219491},
        {2, 8, 3.3404, 13.5, 1217769}, {2, 9, 3.2307, 13.6, 1212563},
        {3, 10, 3.1973, 13.5, 1218659}, {3, 11, 3.0905, 13.5, 1218844},
        {3, 12, 2.8706, 13.5, 1218884}, {3, 13, 2.8091, 13.5, 1219356},
        {3, 14, 2.9234, 13.5, 1219154}, {4, 15, 2.8105, 13.5, 1218519},
        {4, 16, 2.7099, 13.5, 1218501}, {4, 17, 2.6585, 13.5, 1219962},
        {4, 18, 2.6450, 13.5, 1217646}, {4, 19, 2.5029, 13.5, 1222956},
        {5, 20, 2.5694, 13.5, 1218991}, {5, 21, 2.3980, 13.5, 1220456},
        {5, 22, 2.4578, 13.6, 1211158}, {5, 23, 2.4744, 13.5, 1221190},
        {5, 24, 2.4042, 13.5, 1219974}, {6, 25, 2.4533, 13.5, 1219502},
        {6, 26, 2.2965, 13.5, 1222409}, {6, 27, 2.3483, 13.5, 1218388},
        {6, 28, 2.2285, 13.6, 1211756}, {6, 29, 2.3789, 13.5, 1218988},
        {7, 30, 2.2882, 13.5, 1220468}, {7, 31, 2.2796, 13.5, 1221379},
        {7, 32, 2.1150, 13.5, 1219760}, {7, 33, 2.0540, 13.5, 1222718},
        {7, 34, 2.0467, 13.5, 1218413}, {8, 35, 2.1387, 13.5, 1218671},
        {8, 36, 2.1068, 13.5, 1221774}, {8, 37, 2.1524, 13.5, 1218491},
        {8, 38, 2.0478, 13.5, 1219662}, {8, 39, 2.0622, 13.6, 1212871},
        {9, 40, 2.0716, 13.5, 1219194}, {9, 41, 1.9681, 13.5, 1220054},
        {9, 42, 1.9333, 13.6, 1213076}, {9, 43, 1.8340, 13.5, 1217822},
        {9, 44, 1.8214, 13.5, 1220456}, {10, 45, 1.9339, 13.5, 1218844},
        {10, 46, 1.9566, 13.5, 1218501}, {10, 47, 1.8080, 13.5, 1220667},
        {10, 48, 1.8306, 13.5, 1220790}, {10, 49, 1.8384, 13.5, 1218844},
    };
    char buf[96];
    for (const auto& s : steps) {
        std::snprintf(buf, sizeof(buf), "[epoch %d/10] step %d: loss %.4f "
                                        "(%.1f ms, %lld tok/s)",
                      static_cast<int>(s[0]), static_cast<int>(s[1]), s[2], s[3],
                      static_cast<long long>(s[4]));
        con.out(buf);
    }
    con.out("Training complete!");
    con.out("Saving model to weights/stories15M_finetuned.bin...");
    con.out("Saved 153 weights to weights/stories15M_finetuned.bin");
    con.out("Done!");
    con.print(prompt + " \xe2\x96\x88");
}

void scene_syntax(rich::Console& con) {
    // VS dark theme approximated with the terminal palette:
    // identifiers bright_blue, method calls yellow, punctuation plain.
    const std::string v = "[bright_blue]", m = "[yellow]";
    auto emit = [&](const std::string& code) { con.print(code); };
    emit(v + "builder[/bright_blue].[bright_blue]Services[/bright_blue]." +
         m + "AddRazorPages[/yellow]();");
    con.line();
    emit("[blue]var[/blue] " + v + "app[/bright_blue] = " +
         v + "builder[/bright_blue]." + m + "Build[/yellow]();");
    con.line();
    emit(v + "app[/bright_blue]." + m + "UseRouting[/yellow]();");
    con.line();
    emit(v + "app[/bright_blue]." + m + "MapRazorPages[/yellow]();");
    con.line();
    emit(v + "app[/bright_blue]." + m + "Run[/yellow]();");
}

void scene_traceback(rich::Console& con) {
    const std::string pc =
        "/home/ben/miniconda3/envs/llama_factory/lib/python3.10/site-packages/";
    con.print("Traceback (most recent call last):");
    con.print("[cyan]  File \"" + pc + "transformers/trainer.py\"[/cyan]" +
              ", line 3415, in _load_best_model");
    con.out("    state_dict = torch.load(best_adapter_model_path, "
            "map_location=\"cpu\")");
    con.print("[cyan]  File \"" + pc + "torch/serialization.py\"[/cyan]" +
              ", line 1028, in load");
    con.out("    return _legacy_load(opened_file, map_location, pickle_module, "
            "**pickle_load_args)");
    con.print("[cyan]  File \"" + pc + "torch/serialization.py\"[/cyan]" +
              ", line 1246, in _legacy_load");
    con.out("    magic_number = pickle_module.load(f, **pickle_load_args)");
    con.print("[red]_pickle.UnpicklingError[/red]: pickle data was truncated");
}

void scene_repl(rich::Console& con) {
    auto req = [&](int n, const std::string& code) {
        con.print("[bold green]In [" + std::to_string(n) + "]:[/bold green] " + code);
        con.line();
    };
    auto rep = [&](int n, const std::string& value) {
        con.print("[red]Out[" + std::to_string(n) + "]:[/red] " + value);
        con.line();
    };
    req(1, "[green]import[/green] sys");
    req(2, "sys.[cyan]getrefcount[/cyan](1)");
    rep(2, "4294967295");
    req(3, "sys.[cyan]getrefcount[/cyan](2)");
    rep(3, "4294967295");
    req(4, "sys.[cyan]getrefcount[/cyan]([green]None[/green])");
    rep(4, "4294967295");
}

// ── renderable scenes ───────────────────────────────────────────────────────

void scene_tree(rich::Console& con) {
    auto tree = rich::tree::Tree(std::string("[bold blue].[/bold blue]"));
    tree.add(rich::AnyRenderable(rich::text::Text("about.html")));
    tree.add(rich::AnyRenderable(rich::text::Text("contact.html")));
    auto& css = tree.add(std::string("[bold blue]css[/bold blue]"));
    css.add(rich::AnyRenderable(rich::text::Text("style.css")));
    auto& img = tree.add(std::string("[bold blue]img[/bold blue]"));
    img.add(rich::AnyRenderable(
        rich::text::Text("background.png", rich::parse_style_def("magenta"))));
    img.add(rich::AnyRenderable(
        rich::text::Text("logo.png", rich::parse_style_def("magenta"))));
    tree.add(rich::AnyRenderable(rich::text::Text("index.html")));
    con.print(rich::AnyRenderable(std::move(tree)));
    con.print("[grey37]2 directories, 5 files[/grey37]");
}

void scene_columns(rich::Console& con) {
    // The port's Group renders children sequentially, so the two-column
    // layout is built line by line (left green, right red, gap in the
    // middle — as in the source image).
    std::string out;
    for (char c = 'a'; c <= 'z'; ++c) {
        const std::string left =
            std::string("[green]M  ") + c + ".txt[/green]";
        const std::string right = std::string("[red] M ") + c + ".txt[/red]";
        out += left + "      " + right + "\n";
    }
    out.pop_back();
    con.print(rich::AnyRenderable(rich::text::Text::from_markup(out)));
}

void progress_task_frame(rich::Console& con, const std::string& desc, double total,
                         double completed, const std::string& units,
                         const std::string& speed, const std::string& eta) {
    std::vector<rich::progress::Progress::AnyColumn> cols{
        rich::progress::Progress::AnyColumn::of(std::make_shared<rich::progress::SpinnerColumn>(
            rich::progress::SpinnerColumn("dots"))),
        rich::progress::Progress::AnyColumn::of_text("{task.description}"),
        rich::progress::Progress::AnyColumn::of(std::make_shared<rich::progress::BarColumn>(
            rich::progress::BarColumn(40, "grey10", "red"))),
        rich::progress::Progress::AnyColumn::of_text("{task.percentage:4.0f}%"),
        rich::progress::Progress::AnyColumn::of_text(
            units == "GB"
                ? std::string("{task.completed:.1f}/{task.total:.1f} GB")
                : std::string("{task.completed:.0f}/{task.total:.0f}")),
        rich::progress::Progress::AnyColumn::of_text("[green]" + speed + "[/green]"),
        rich::progress::Progress::AnyColumn::of_text("[red]" + eta + "[/red]"),
    };
    rich::progress::Progress progress(std::move(cols));
    progress.set_console(&con);
    progress.add_task(desc, total, completed);
    progress.start();
    progress.stop();
}

void scene_progress(rich::Console& con) {
    // Two independent one-task frames (per-task column sets are not part of
    // the port; the image's two rows differ in units/speed/ETA).
    progress_task_frame(con, "Downloading...", 10.0, 6.6, "GB", "10.8 MB/s",
                        "0:05:07");
    con.line();
    progress_task_frame(con, "Processing...", 1000.0, 240.0, "", "12.3 it/s",
                        "0:01:02");
}

// ── animated scenes ─────────────────────────────────────────────────────────

std::vector<rich_imgs::Frame> scene_spinners(size_t width, int frames) {
    const auto& defs = rich::status::spinner_defs();
    std::vector<rich_imgs::Frame> out;
    const int interval = defs.empty() ? 80 : static_cast<int>(defs[0].interval_ms);
    for (int f = 0; f < frames; ++f) {
        out.push_back(capture_scene(
            width,
            [&](rich::Console& con) {
                for (const auto& d : defs) {
                    const auto frame =
                        d.frames[static_cast<size_t>(f) % d.frames.size()];
                    con.print("[cyan]" + frame + "[/cyan]  " + d.name);
                }
            },
            interval));
    }
    return out;
}

std::vector<rich_imgs::Frame> scene_status(size_t width, int frames) {
    const auto& defs = rich::status::spinner_defs();
    const rich::status::SpinnerDef* dots = &defs[0];
    for (const auto& d : defs)
        if (d.name == "dots") dots = &d;
    std::vector<rich_imgs::Frame> out;
    for (int f = 0; f < frames; ++f) {
        const auto frame =
            dots->frames[static_cast<size_t>(f) % dots->frames.size()];
        out.push_back(capture_scene(
            width,
            [&](rich::Console& con) { con.print("[cyan]" + frame + "[/cyan] Loading unicorns"); },
            static_cast<int>(dots->interval_ms)));
    }
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: rich_imgs <scene> [--width N] [--frames N] <out.json>\n"
                  << "scenes: print hello will log inspect syntax traceback repl "
                     "tree columns progress spinners status\n";
        return 1;
    }
    const std::string scene = argv[1];
    size_t width = 80;
    int frames = 12;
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

    // Per-scene default widths (chosen so the content fits, like the sources).
    if (scene == "hello")
        width = 60;
    else if (scene == "will")
        width = 70;
    else if (scene == "log")
        width = 104;
    else if (scene == "inspect") width = 74;
    else if (scene == "syntax") width = 34;
    else if (scene == "traceback") width = 92;
    else if (scene == "repl") width = 32;
    else if (scene == "tree") width = 28;
    else if (scene == "columns") width = 26;
    else if (scene == "progress") width = 92;
    else if (scene == "spinners") width = 34;
    else if (scene == "status") width = 24;

    std::string json;
    if (scene == "spinners") {
        json = rich_imgs::to_json_frames(scene_spinners(width, frames));
    } else if (scene == "status") {
        json = rich_imgs::to_json_frames(scene_status(width, frames));
    } else {
        const bool known = scene == "print" || scene == "hello" ||
                           scene == "will" || scene == "log" ||
                           scene == "inspect" || scene == "syntax" ||
                           scene == "traceback" || scene == "repl" ||
                           scene == "tree" || scene == "columns" ||
                           scene == "progress";
        if (!known) {
            std::cerr << "unknown scene: " << scene << "\n";
            return 1;
        }
        json = rich_imgs::to_json(capture_scene(width,
            [&](rich::Console& con) {
                if (scene == "print") scene_print(con);
                else if (scene == "hello") scene_hello(con);
                else if (scene == "will") scene_will(con);
                else if (scene == "log") scene_log(con);
                else if (scene == "inspect") scene_inspect(con);
                else if (scene == "syntax") scene_syntax(con);
                else if (scene == "traceback") scene_traceback(con);
                else if (scene == "repl") scene_repl(con);
                else if (scene == "tree") scene_tree(con);
                else if (scene == "columns") scene_columns(con);
                else scene_progress(con);
            }));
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
