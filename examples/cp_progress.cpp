// Counterpart of rich/examples/cp_progress.py — a minimal cp clone with a
// progress bar.
// Usage: cp_progress SRC DST
#include <rich_core.h>
#include <progress/Progress.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <progress/Progress.h>
#include "example_util.h"

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cout << "Copy a file with a progress bar.\n";
        std::cout << "Usage:\n\tcp_progress SRC DST" << std::endl;
        return 1;
    }
    rich::Console console;
    rich::progress::Progress progress;
    progress.set_console(&console);
    progress.set_get_time(rich_examples::steady_s);
    progress.start();
    {
        const std::string desc =
            std::filesystem::path(argv[1]).filename().string();
        // Python: progress.open(src, "rb", description=desc) — total
        // defaults to the file size.
        auto src = progress.open(argv[1], "rb", std::nullopt, std::nullopt, desc);
        std::ofstream dst(argv[2], std::ios::binary);
        for (;;) {
            // shutil.copyfileobj chunk size (1 MiB).
            auto data = src.read(1 << 20);
            if (data.empty()) break;
            dst.write(data.data(), data.size());
            if (!dst) break;
        }
    }
    progress.stop();
    return 0;
}
