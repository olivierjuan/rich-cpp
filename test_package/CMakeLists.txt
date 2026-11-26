cmake_minimum_required(VERSION 3.20)
project(test_package LANGUAGES CXX)

# Locates the rich package built by the recipe (CMakeDeps generates
# rich-config.cmake / rich-targets.cmake from the package info).
find_package(rich CONFIG REQUIRED)

add_executable(test_package test_package.cpp)
target_link_libraries(test_package PRIVATE rich::rich_core)
target_compile_features(test_package PRIVATE cxx_std_20)
