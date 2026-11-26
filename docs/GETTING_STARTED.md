# Getting Started with C++ Rich

1. Clone the repository.
2. Build with CMake: `cmake -S . -B build && cmake --build build`.
3. Link `rich_core` to your project.
4. See `examples/` for usage.

## Packaging

- **CMake**: `cmake --install build --prefix <prefix>`, then downstream
  `find_package(rich CONFIG REQUIRED)` + link `rich::rich_core`
  (see `examples/find_package_smoke/`).
- **Conan 2**: `conan create .` builds `rich/0.0.1` (library only — the
  `RICH_BUILD_EXAMPLES`/`RICH_BUILD_TESTS`/`RICH_BUILD_IMGS` options skip
  the demo targets in the package build) and runs `test_package/`.
  Consumers: `conan add rich/0.0.1@`, then `requires = "rich/[>=0.0.1]"`
  with the `CMakeToolchain`/`CMakeDeps` generators; the profile needs
  C++20 (`-s compiler.cppstd=20`). The package exposes the same
  `rich::rich_core` target as the CMake install (plus a `rich::rich`
  alias).

## Code style

LLVM style. Format C++ files with `clang-format`; the root `.clang-format`
pins the configuration (based on llvm-project's, `Standard: c++20`,
include order preserved). Generated headers (`cell_table.h`, `emoji_table.h`)
are auto-formatted by their generators in `scripts/`.
