cmake_minimum_required(VERSION 3.20)
project(rich LANGUAGES CXX VERSION 0.0.1)

set(RICH_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/rich-cpp)
include_directories(${RICH_SRC})

# Build scope. Defaults keep in-tree `cmake -S . -B build` building
# everything as before; packagers (e.g. conan) set these to OFF and build
# the library only.
option(RICH_BUILD_EXAMPLES "Build demo/example binaries" ON)
option(RICH_BUILD_TESTS "Build the Catch2 oracle test runner" ON)
option(RICH_BUILD_IMGS "Build the image scene-capture binary" ON)

# Core library
add_library(rich_core SHARED src/rich-cpp/core/rich_core.cpp
                            src/rich-cpp/traceback/traceback.cpp)
target_include_directories(rich_core PUBLIC
    $<BUILD_INTERFACE:${RICH_SRC}/core>
    $<INSTALL_INTERFACE:include/rich>)
target_compile_features(rich_core PUBLIC cxx_std_20)

if(RICH_BUILD_EXAMPLES)
    # Demo binaries
    add_executable(run_quick examples/quick.cpp)
    target_link_libraries(run_quick PRIVATE rich_core)
endif()

if(RICH_BUILD_TESTS)
    # Oracle validation runner: every case compares the rendered bytes with
    # the golden output recorded from Python Rich (tests/oracle_expected.h).
    # Catch2 is test-only and comes from conan (see conanfile.py).
    find_package(Catch2 3 REQUIRED)
    add_executable(test_runner tests/test_runner.cpp tests/oracle_expected.h)
    target_link_libraries(test_runner PRIVATE rich_core Catch2::Catch2WithMain)
endif()

# ── Python example counterparts (rich/examples/*.py) ──────────────────────────
if(RICH_BUILD_EXAMPLES)
set(rich_example_names
    attrs
    bars
    columns
    cp_progress
    downloader
    dynamic_progress
    exception
    export
    file_progress
    fullscreen
    group
    group2
    highlighter
    jobs
    justify
    justify2
    layout
    link
    listdir
    live_progress
    log
    overflow
    padding
    print_calendar
    rainbow
    recursive_error
    repr
    save_table_svg
    screen
    spinners
    status
    suppress
    table
    table_movie
    top_lite_simulator
    tree)
foreach(ex ${rich_example_names})
    add_executable(ex_${ex} examples/${ex}.cpp)
    target_link_libraries(ex_${ex} PRIVATE rich_core)
endforeach()
endif()

if(RICH_BUILD_IMGS)
    # imgs: scene capture for the PNG/GIF replicas of rich/imgs/*
    # (imgs/scenes.cpp + img_capture.h; rasterized by build/imggen/*.py)
    add_executable(rich_imgs imgs/scenes.cpp)
    target_link_libraries(rich_imgs PRIVATE rich_core)
endif()

# ── Install & export ──────────────────────────────────────────────────────────
include(GNUInstallDirs)

install(TARGETS rich_core
        EXPORT rich-targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Installed layout mirrors the in-tree include roots (<rich_core.h> and
# <module/Header.h>): core headers flat at the top level, other modules
# nested under their directory name.
install(DIRECTORY src/rich-cpp/core/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rich
        FILES_MATCHING PATTERN "*.h")
install(DIRECTORY src/rich-cpp/panel src/rich-cpp/progress src/rich-cpp/inspect
                  src/rich-cpp/scope src/rich-cpp/highlight src/rich-cpp/markdown
                  src/rich-cpp/json src/rich-cpp/unicode src/rich-cpp/traceback
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/rich
        FILES_MATCHING PATTERN "*.h")

install(EXPORT rich-targets
        FILE rich-targets.cmake
        NAMESPACE rich::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/rich)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    ${CMAKE_BINARY_DIR}/rich-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/rich-config.cmake.in
    ${CMAKE_BINARY_DIR}/rich-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/rich)

install(FILES
    ${CMAKE_BINARY_DIR}/rich-config.cmake
    ${CMAKE_BINARY_DIR}/rich-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/rich)

# Downstream smoke test lives in examples/find_package_smoke/ and is verified
# by CI after `cmake --install` (see .github/workflows/ci.yml).
