// Counterpart of rich/examples/tree.py — a tree of files / directories.
// Usage: tree DIRECTORY
#include <rich_core.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <panel/Tree.h>
#include <string>
#include <vector>
#include <Text.h>
#include <panel/Panel.h>
#include <Filesize.h>

namespace fs = std::filesystem;

// rich.markup.escape (no markup in filenames)
static std::string escape_markup(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '[' || c == ']') out += "[/";
        out += c;
    }
    return out;
}

static void walk_directory(const fs::path& directory, rich::tree::Tree& tree) {
    std::vector<fs::path> paths;
    for (const auto& entry : fs::directory_iterator(directory))
        paths.push_back(entry.path());
    // Sort dirs first then by filename (case-insensitive).
    std::sort(paths.begin(), paths.end(), [](const fs::path& a, const fs::path& b) {
        const bool af = fs::is_regular_file(a), bf = fs::is_regular_file(b);
        if (af != bf) return !af;
        auto lower = [](std::string s) {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c) { return std::tolower(c); });
            return s;
        };
        return lower(a.filename().string()) < lower(b.filename().string());
    });
    for (const auto& path : paths) {
        const auto name = path.filename().string();
        if (name.empty() || name.front() == '.')
            continue;  // remove hidden files
        if (fs::is_directory(path)) {
            // Python: style = "dim" if name.startswith("__") else "" —
            // C++ Tree::Options uses nullopt for "inherit" ("" is not a
            // style name).
            rich::tree::Tree::Options opts;
            if (name.rfind("__", 0) == 0)
                opts.style = opts.guide_style = std::string("dim");
            auto branch = tree.add(
                std::string("[bold magenta]:open_file_folder: [link file://") +
                    path.string() + "]" + escape_markup(name),
                opts);
            walk_directory(path, branch);
        } else {
            auto text_filename =
                rich::text::Text(name, rich::parse_style_def("green"));
            text_filename.highlight_regex(R"(\..*$)", "bold red");
            text_filename.stylize("link file://" + path.string());
            const auto file_size =
                static_cast<long long>(fs::file_size(path));
            text_filename.append(
                " (" + rich::filesize::decimal(file_size) + ")",
                rich::parse_style_def("blue"));
            const std::string icon =
                path.extension() == ".py" ? "\xF0\x9F\x90\x8D "  // 🐍
                                          : "\xF0\x9F\x93\x84 ";  // 📄
            rich::text::Text line(icon);
            line.append(text_filename);
            tree.add(rich::AnyRenderable(std::move(line)));
        }
    }
}

int main(int argc, char** argv) {
    rich::Console console;
    if (argc < 2) {
        console.print("[b]Usage:[/] tree <DIRECTORY>");
        return 1;
    }
    const fs::path directory = fs::absolute(argv[1]);
    std::error_code ec;
    if (!fs::is_directory(directory, ec)) {
        std::cerr << "not a directory: " << directory << std::endl;
        return 1;
    }
    auto tree = rich::tree::Tree(
        std::string(":open_file_folder: [link file://") + directory.string() +
            "]" + directory.string(),
        rich::tree::Tree::Options{.guide_style = "bold bright_blue"});
    walk_directory(directory, tree);
    console.print(rich::AnyRenderable(std::move(tree)));
    return 0;
}
