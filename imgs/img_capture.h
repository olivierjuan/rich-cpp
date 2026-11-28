#pragma once
// Frame capture for PNG/GIF screenshots of the rich-cpp port
// (replicas of the rich/imgs/* images). A scene renders into a Console of a
// fixed width; the recorded segments are flattened into a grid of styled
// cells using the SAME color resolution as Console::export_svg (theme
// defaults, reverse, dim blending), then dumped as JSON for a Python/PIL
// rasterizer (build/imggen/render.py, gif.py).
#include <rich_core.h>
#include <svg.h>
#include <cstdint>
#include <unicode/unicode.h>
#include <string>
#include <vector>

namespace rich_imgs {

// 1<<0 bold, 1<<1 italic, 1<<2 underline, 1<<3 strikethrough
struct Cell {
  std::string utf8; // exactly one cell (UTF-8), " " by default
  uint32_t fg{0};   // 0xRRGGBB
  uint32_t bg{0};   // 0xRRGGBB
  unsigned flags{0};
};

struct Frame {
  size_t width{0};
  size_t height{0};
  int duration_ms{100};    // GIF frame duration
  std::vector<Cell> cells; // width * height, row-major
};

inline uint32_t pack_rgb(const rich::svg::Triplet &t) {
  return (static_cast<uint32_t>(t.r) << 16) |
         (static_cast<uint32_t>(t.g) << 8) | static_cast<uint32_t>(t.b);
}

// Same resolution rules as Console::export_svg.
inline void resolve_style(const rich::Style &st, rich::svg::Triplet &fg,
                          rich::svg::Triplet &bg) {
  const bool none = rich::svg::is_none_style(st);
  fg = (none || st.color.type == rich::Color::Type::None)
           ? rich::svg::theme_foreground()
           : rich::svg::truecolor(st.color, true);
  bg = (none || st.bg_color.type == rich::Color::Type::None)
           ? rich::svg::theme_background()
           : rich::svg::truecolor(st.bg_color, false);
  if (st.reverse)
    std::swap(fg, bg);
  if (st.dim)
    fg = rich::svg::blend(fg, bg, 0.4);
}

// Decode one UTF-8 code point from s at byte offset i (returns bytes consumed;
// 0 at the end, 1 for an invalid/over-long sequence -> the byte is kept as-is).
inline int utf8_step(const std::string &s, size_t i) {
  const unsigned char c = static_cast<unsigned char>(s[i]);
  int need = 0;
  if (c < 0x80)
    need = 1;
  else if ((c >> 5) == 0x6)
    need = 2;
  else if ((c >> 4) == 0xE)
    need = 3;
  else if ((c >> 3) == 0x1E)
    need = 4;
  if (need < 2)
    return need;
  for (int k = 1; k < need; ++k) {
    if (i + static_cast<size_t>(k) >= s.size() ||
        (static_cast<unsigned char>(s[i + k]) >> 6) != 0x2)
      return 1;
  }
  return need;
}

// Flatten the console's recorded segments into a cell grid of `width` cells
// per row. split_lines already pads every row to width; the trailing "\n"
// segment of each row is dropped.
inline Frame capture(const rich::Console &console, size_t width,
                     int duration_ms = 100) {
  const auto lines = rich::svg::split_lines(console.recorded_segments(), width);
  Frame f;
  f.width = width;
  f.height = lines.size();
  f.duration_ms = duration_ms;
  f.cells.resize(width * lines.size());
  // Theme-default cell for padding / blanks.
  rich::svg::Triplet dfg, dbg;
  {
    rich::Style empty;
    resolve_style(empty, dfg, dbg);
  }
  const uint32_t dfgp = pack_rgb(dfg), dbgp = pack_rgb(dbg);
  for (size_t y = 0; y < lines.size(); ++y)
    for (size_t x = 0; x < width; ++x)
      f.cells[y * width + x] = {std::string(" "), dfgp, dbgp, 0u};

  for (size_t y = 0; y < lines.size(); ++y) {
    size_t x = 0;
    for (const auto &seg : lines[y]) {
      if (seg.text.empty() || seg.text[0] == '\n')
        continue;
      rich::svg::Triplet fg, bg;
      resolve_style(seg.style, fg, bg);
      const uint32_t fgp = pack_rgb(fg), bgp = pack_rgb(bg);
      unsigned flags = 0;
      if (seg.style.bold)
        flags |= 1u;
      if (seg.style.italic)
        flags |= 2u;
      if (seg.style.underline)
        flags |= 4u;
      if (seg.style.strike)
        flags |= 8u;
      size_t last_base = std::string::npos;
      for (size_t i = 0; i < seg.text.size();) {
        if (x >= width)
          break;
        const int step = utf8_step(seg.text, i);
        const std::string_view glyph =
            std::string_view(seg.text).substr(i, step);
        const int gc = rich::unicode::character_cell_size(glyph);
        if (gc <= 0) {
          // Zero-cell codepoint: a variation selector (U+FE0F emoji
          // presentation) or combining mark modifies the PREVIOUS glyph, so
          // append it to that cell's text - dropping it would turn
          // '⬆️' into plain '⬆' and lose the color-emoji rendering. A
          // stray one with no base is consumed (stays blank).
          if (last_base != std::string::npos)
            f.cells[y * width + last_base].utf8 += glyph;
          i += static_cast<size_t>(step);
          continue;
        }
        f.cells[y * width + x] = {std::string(glyph), fgp, bgp, flags};
        last_base = x;
        if (gc > 1 && x + 1 < width)
          f.cells[y * width + x + 1] = {std::string(""), fgp, bgp, flags};
        x += static_cast<size_t>(gc);
        i += static_cast<size_t>(step);
      }
    }
  }
  return f;
}

inline std::string json_escape(const std::string &s) {
  std::string out;
  for (const char c : s) {
    if (c == '"' || c == '\\')
      out += '\\';
    out += c;
  }
  return out;
}

inline std::string to_json(const Frame &f) {
  std::string out = "{\"width\":" + std::to_string(f.width) +
                    ",\"height\":" + std::to_string(f.height) +
                    ",\"duration_ms\":" + std::to_string(f.duration_ms) +
                    ",\"rows\":[";
  for (size_t y = 0; y < f.height; ++y) {
    if (y)
      out += ",";
    out += "[";
    for (size_t x = 0; x < f.width; ++x) {
      const auto &c = f.cells[y * f.width + x];
      if (x)
        out += ",";
      out += "[\"" + json_escape(c.utf8) + "\"," + std::to_string(c.fg) + "," +
             std::to_string(c.bg) + "," + std::to_string(c.flags) + "]";
    }
    out += "]";
  }
  out += "]}";
  return out;
}

inline std::string to_json_frames(const std::vector<Frame> &frames) {
  std::string out = "{\"frames\":[";
  for (size_t i = 0; i < frames.size(); ++i) {
    if (i)
      out += ",";
    out += to_json(frames[i]);
  }
  out += "]}";
  return out;
}

} // namespace rich_imgs
