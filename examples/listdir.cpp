// Counterpart of rich/examples/listdir.py
// Usage: listdir DIRECTORY
#include <rich_core.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <panel/Columns.h>
#include <string>
#include <vector>
#include <Text.h>
#include <panel/Panel.h>

namespace fs = std::filesystem;

static rich::text::Text make_filename_text(const fs::path& root,
                                           const std::string& filename) {
    fs::path path = fs::absolute(root / filename);
    bool is_dir = fs::is_directory(path);
    auto text = rich::text::Text(filename,
                                 rich::parse_style_def(is_dir ? "bold blue"
                                                             : "default"));
    text.stylize("link file://" + path.string());
    text.highlight_regex(R"(\..*?$)", "bold");
    return text;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: listdir DIRECTORY" << std::endl;
        return 1;
    }
    rich::Console console;
    fs::path root_path(argv[1]);
    std::error_code ec;
    if (!fs::is_directory(root_path, ec)) {
        std::cerr << "not a directory: " << root_path << std::endl;
        return 1;
    }

    std::vector<std::string> filenames;
    for (const auto& entry : fs::directory_iterator(root_path)) {
        const auto name = entry.path().filename().string();
        if (!name.empty() && name.front() != '.')
            filenames.push_back(name);
    }
    std::sort(filenames.begin(), filenames.end(), [](const auto& a, const auto& b) {
        auto la = a, lb = b;
        std::transform(la.begin(), la.end(), la.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        std::transform(lb.begin(), lb.end(), lb.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        return la < lb;
    });

    std::vector<rich::AnyRenderable> filename_text;
    for (const auto& name : filenames)
        filename_text.push_back(
            rich::AnyRenderable(make_filename_text(root_path, name)));

    rich::decorator::Columns columns(
        filename_text,
        rich::decorator::Columns::Options{.equal = true, .column_first = true});
    console.print(rich::AnyRenderable(std::move(columns)));
    return 0;
}
