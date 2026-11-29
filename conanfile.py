from conan import ConanFile
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout


class RichCppConan(ConanFile):
    """C++20 port of Python rich 15.0.0 — rich text and rendering for the
    terminal. Zero third-party dependencies; shared library `rich_core`."""

    name = "rich"
    version = "0.0.1"
    description = (
        "C++20 port of Python rich 15.0.0 — rich text and rendering for "
        "the terminal. Zero third-party dependencies."
    )
    topics = ("terminal", "cli", "text", "tui", "rich")
    package_type = "shared-library"
    settings = "os", "arch", "compiler", "build_type"
    options = {"tests": [True, False]}
    default_options = {"tests": False}
    # Build inputs only — the rest of the repo (examples, tests, docs,
    # .venv) is not part of the package.
    exports_sources = (
        "CMakeLists.txt",
        "cmake/*",
        "src/rich-cpp/**",
    )

    def layout(self):
        cmake_layout(self)

    def requirements(self):
        # Test-only dependency: the library itself stays dependency-free.
        if self.options.tests:
            self.test_requires("catch2/3.8.1")

    def generate(self):
        tc = CMakeToolchain(self)
        # Package builds ship the library only; -o "&:tests=True" opts in.
        tc.variables["RICH_BUILD_EXAMPLES"] = False
        tc.variables["RICH_BUILD_TESTS"] = self.options.tests
        tc.variables["RICH_BUILD_IMGS"] = False
        tc.generate()
        # Catch2's config files (tests only) come from CMakeDeps.
        CMakeDeps(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        # Match the target exported by the CMake package (rich::rich_core in
        # rich-targets.cmake); keep rich::rich as the conventional alias.
        self.cpp_info.set_property("cmake_target_name", "rich::rich_core")
        self.cpp_info.set_property("cmake_target_aliases", ["rich::rich"])
        # Installed headers live under include/rich/ (core headers flat,
        # modules nested), mirroring the in-tree include roots:
        # #include <rich_core.h>, #include <panel/table.h>, ...
        self.cpp_info.includedirs = ["include/rich"]
        self.cpp_info.libs = ["rich_core"]
