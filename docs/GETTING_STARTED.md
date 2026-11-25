# Getting Started with C++ Rich

1. Clone the repository.
2. Build with CMake: `cmake -S . -B build && cmake --build build`.
3. Link `rich_core` to your project.
4. See `examples/` for usage.

## Code style

LLVM style. Format C++ files with `clang-format`; the root `.clang-format`
pins the configuration (based on llvm-project's, `Standard: c++20`,
include order preserved). Generated headers (`cell_table.h`, `emoji_table.h`)
are auto-formatted by their generators in `scripts/`.
