// Counterpart of rich/examples/file_progress.py — read a file while a
// progress bar tracks the read position.
// Divergence: no network; the file is read locally. The file path comes
// from argv[1] (default: this example's own source file).
#include <rich_core.h>
#include <progress/Progress.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <progress/Progress.h>
#include "example_util.h"

int main(int argc, char** argv) {
    const auto demo = rich_examples::parse(argc, argv);
    const std::string path = (argc > 1) ? argv[1] : __FILE__;

    auto filebuf = std::make_shared<std::filebuf>();
    if (!filebuf->open(path.c_str(), std::ios::in | std::ios::binary)) {
        std::cerr << "cannot open " << path << std::endl;
        return 1;
    }
    const auto size = std::filesystem::file_size(path);

    rich::Console console;
    // Python: wrap_file(response, size) — module-level helper over a
    // tracking reader.
    auto ctx = rich::progress::wrap_file(
        filebuf, static_cast<double>(size), &console, "Reading...", false,
        rich_examples::steady_s);
    for (;;) {
        std::string line = ctx.reader().readline();
        if (line.empty()) break;
        // Python: print(line.decode("utf-8"), end="") — the line keeps its
        // trailing newline.
        std::cout << line;
        rich_examples::sleep_s(0.1, demo);
    }
    return 0;
}
