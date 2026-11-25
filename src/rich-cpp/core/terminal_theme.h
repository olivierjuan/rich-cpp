#pragma once
// Port of rich/terminal_theme.py (Python Rich 15.0.0).
//
// TerminalTheme = background color, foreground color, and the 16-entry ANSI
// palette (normal[8] + bright[8]; MONOKAI/DIMMED_MONOKAI/NIGHT_OWLISH/
// SVG_EXPORT_THEME use 9 normal + 7 bright entries). Used by
// Console.export_html / export_svg (theme= keyword) and their save_*
// variants.
#include "palette.h"
#include "rich_export.h"

#include <cstdint>
#include <vector>

namespace rich::terminal_theme {

struct RICH_EXPORT TerminalTheme {
  ColorTriplet background_color;
  ColorTriplet foreground_color;
  // Python TerminalTheme.ansi_colors = Palette(normal + (bright or
  // normal)) — 16 entries, index 0..15.
  Palette ansi_colors;
};

namespace detail {
inline TerminalTheme make_theme(int br, int bg, int bb, int fr, int fg, int fb,
                                std::vector<ColorTriplet> normal,
                                std::vector<ColorTriplet> bright) {
  auto add = [](std::vector<ColorTriplet> &v, int r, int g, int b) {
    v.push_back(ColorTriplet{static_cast<uint8_t>(r), static_cast<uint8_t>(g),
                             static_cast<uint8_t>(b)});
  };
  std::vector<ColorTriplet> all;
  all.reserve(normal.size() + bright.size());
  for (auto &c : normal)
    all.push_back(c);
  for (auto &c : bright)
    all.push_back(c);
  return TerminalTheme{
      ColorTriplet{static_cast<uint8_t>(br), static_cast<uint8_t>(bg),
                   static_cast<uint8_t>(bb)},
      ColorTriplet{static_cast<uint8_t>(fr), static_cast<uint8_t>(fg),
                   static_cast<uint8_t>(fb)},
      Palette(std::move(all))};
}
} // namespace detail

// Python rich.terminal_theme.DEFAULT_TERMINAL_THEME (Console.export_html
// default).
inline const TerminalTheme &kDefaultTerminalTheme() {
  static const TerminalTheme t = detail::make_theme(255, 255, 255, 0, 0, 0,
                                                    {{0, 0, 0},
                                                     {128, 0, 0},
                                                     {0, 128, 0},
                                                     {128, 128, 0},
                                                     {0, 0, 128},
                                                     {128, 0, 128},
                                                     {0, 128, 128},
                                                     {192, 192, 192}},
                                                    {{128, 128, 128},
                                                     {255, 0, 0},
                                                     {0, 255, 0},
                                                     {255, 255, 0},
                                                     {0, 0, 255},
                                                     {255, 0, 255},
                                                     {0, 255, 255},
                                                     {255, 255, 255}});
  return t;
}

// Python rich.terminal_theme.MONOKAI.
inline const TerminalTheme &kMonokai() {
  static const TerminalTheme t = detail::make_theme(12, 12, 12, 217, 217, 217,
                                                    {{26, 26, 26},
                                                     {244, 0, 95},
                                                     {152, 224, 36},
                                                     {253, 151, 31},
                                                     {157, 101, 255},
                                                     {244, 0, 95},
                                                     {88, 209, 235},
                                                     {196, 197, 181},
                                                     {98, 94, 76}},
                                                    {{244, 0, 95},
                                                     {152, 224, 36},
                                                     {224, 213, 97},
                                                     {157, 101, 255},
                                                     {244, 0, 95},
                                                     {88, 209, 235},
                                                     {246, 246, 239}});
  return t;
}

// Python rich.terminal_theme.DIMMED_MONOKAI.
inline const TerminalTheme &kDimmedMonokai() {
  static const TerminalTheme t = detail::make_theme(25, 25, 25, 185, 188, 186,
                                                    {{58, 61, 67},
                                                     {190, 63, 72},
                                                     {135, 154, 59},
                                                     {197, 166, 53},
                                                     {79, 118, 161},
                                                     {133, 92, 141},
                                                     {87, 143, 164},
                                                     {185, 188, 186},
                                                     {136, 137, 135}},
                                                    {{251, 0, 31},
                                                     {15, 114, 47},
                                                     {196, 112, 51},
                                                     {24, 109, 227},
                                                     {251, 0, 103},
                                                     {46, 112, 109},
                                                     {253, 255, 185}});
  return t;
}

// Python rich.terminal_theme.NIGHT_OWLISH.
inline const TerminalTheme &kNightOwlish() {
  static const TerminalTheme t = detail::make_theme(255, 255, 255, 64, 63, 83,
                                                    {{1, 22, 39},
                                                     {211, 66, 62},
                                                     {42, 162, 152},
                                                     {218, 170, 1},
                                                     {72, 118, 214},
                                                     {64, 63, 83},
                                                     {8, 145, 106},
                                                     {122, 129, 129},
                                                     {122, 129, 129}},
                                                    {{247, 110, 110},
                                                     {73, 208, 197},
                                                     {218, 194, 107},
                                                     {92, 167, 228},
                                                     {105, 112, 152},
                                                     {0, 201, 144},
                                                     {152, 159, 177}});
  return t;
}

// Python rich.terminal_theme.SVG_EXPORT_THEME (Console.export_svg default).
inline const TerminalTheme &kSvgExportTheme() {
  static const TerminalTheme t = detail::make_theme(41, 41, 41, 197, 200, 198,
                                                    {{75, 78, 85},
                                                     {204, 85, 90},
                                                     {152, 168, 75},
                                                     {208, 179, 68},
                                                     {96, 138, 177},
                                                     {152, 114, 159},
                                                     {104, 160, 179},
                                                     {197, 200, 198},
                                                     {154, 155, 153}},
                                                    {{255, 38, 39},
                                                     {0, 130, 61},
                                                     {208, 132, 66},
                                                     {25, 132, 233},
                                                     {255, 44, 122},
                                                     {57, 130, 128},
                                                     {253, 253, 197}});
  return t;
}

} // namespace rich::terminal_theme
