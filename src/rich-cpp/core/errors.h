#pragma once
// Port of rich.errors (Python Rich 15.0.0): the named exception hierarchy.
//
// Throw sites wired to C++ equivalents:
//   StyleSyntaxError  — parse_style_def / parse_color_word failures
//                       (Python Style.parse / Color.parse)
//   MissingStyle      — Console::get_style with no theme entry
//   MarkupError       — parse_markup closing-tag mismatch / empty stack
//   NoAltScreen       — update_screen / update_screen_lines outside alt
//   ColorParseError   — Color/Bar construction with an unparseable color
// LiveError, StyleStackError and NotRenderableError are defined in Python
// 15.0.0 but never raised there; they are ported as types for API parity
// (a C++ user catching rich.errors.* by name finds the same surface).
#include "rich_export.h"
#include <stdexcept>
#include <string>

namespace rich {

struct RICH_EXPORT ConsoleError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct RICH_EXPORT StyleError : ConsoleError {
  using ConsoleError::ConsoleError;
};

struct RICH_EXPORT StyleSyntaxError : StyleError {
  using StyleError::StyleError;
};

struct RICH_EXPORT MissingStyle : StyleError {
  using StyleError::StyleError;
};

struct RICH_EXPORT StyleStackError : ConsoleError {
  using ConsoleError::ConsoleError;
};

struct RICH_EXPORT NotRenderableError : ConsoleError {
  using ConsoleError::ConsoleError;
};

struct RICH_EXPORT MarkupError : ConsoleError {
  using ConsoleError::ConsoleError;
};

struct RICH_EXPORT LiveError : ConsoleError {
  using ConsoleError::ConsoleError;
};

struct RICH_EXPORT NoAltScreen : ConsoleError {
  using ConsoleError::ConsoleError;
};

// Python rich._win32_console.LegacyWindowsError (re-exported by
// rich._windows): raised when the Windows console API fails on a
// non-console stream (C++: GetConsoleMode failure paths).
struct RICH_EXPORT LegacyWindowsError : ConsoleError {
  using ConsoleError::ConsoleError;
};

// Python rich.color.ColorParseError (rich/color.py) — raised by Color.parse
// and by any Style/Bar construction that parses a color name.
struct RICH_EXPORT ColorParseError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

// Python rich.theme.ThemeStackError: base exception for theme-stack errors.
struct RICH_EXPORT ThemeStackError : ConsoleError {
  using ConsoleError::ConsoleError;
};

} // namespace rich
