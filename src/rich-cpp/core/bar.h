#pragma once
// Port of rich.bar.Bar (Python Rich 15.0.0) — the solid block bar
// renderable: BEGIN_BLOCK_ELEMENTS / END_BLOCK_ELEMENTS / FULL_BLOCK with
// eighth-block precision on both edges.
#include <rich_core.h>
#include <algorithm>
#include <string>
#include <vector>

namespace rich {

// bar.py BEGIN_BLOCK_ELEMENTS (left edge, 1/8..7/8).
inline constexpr std::string_view kBeginBlockElements[8] = {"█", "█", "█", "▐",
                                                            "▐", "▐", "▕", "▕"};
// bar.py END_BLOCK_ELEMENTS (right edge, 1/8..7/8).
inline constexpr std::string_view kEndBlockElements[8] = {" ", "▏", "▎", "▍",
                                                          "▌", "▋", "▊", "▉"};
// bar.py FULL_BLOCK.
inline constexpr std::string_view kFullBlock = "█";

namespace detail {
// bar.py: self.style = Style(color=color, bgcolor=bgcolor) — colors are
// parsed at construction (Color.parse -> ColorParseError on bad input).
inline Color parse_bar_color(std::string_view w) {
  try {
    return parse_style_def(w).color;
  } catch (const StyleSyntaxError &) {
    throw ColorParseError(std::string("'") + std::string(w) +
                          "' is not a valid color");
  }
}
} // namespace detail

struct Bar {
  double size;
  double begin;                // clamped >= 0 (Python: max(begin, 0))
  double end;                  // clamped <= size (Python: min(end, size))
  std::optional<size_t> width; // nullopt = console max width
  Style style;

  // Python Bar(size, begin, end, *, width=None, color="default",
  // bgcolor="default").
  Bar(double size, double begin, double end,
      std::optional<size_t> width = std::nullopt,
      std::string_view color = "default", std::string_view bgcolor = "default")
      : size(size), begin(std::max(begin, 0.0)), end(std::min(end, size)),
        width(width) {
    style.color = detail::parse_bar_color(color);
    style.bg_color = detail::parse_bar_color(bgcolor);
  }
};

inline std::vector<Segment> render_item(const Bar &b, const Console &,
                                        const Options &opt) {
  const size_t max_w = (opt.width > 0) ? opt.width : 80;
  const size_t width = b.width ? std::min(*b.width, max_w) : max_w;

  std::vector<Segment> out;
  if (b.begin >= b.end) {
    out.push_back({std::string(width, ' '), b.style});
    out.push_back({std::string("\n"), Style{}});
    return out;
  }
  // Python: int(width * 8 * begin / size) — float math, truncation.
  const auto eights = [&b, width](double v) {
    return static_cast<long long>(static_cast<double>(width) * 8.0 * v /
                                  b.size);
  };
  const long long prefix_eights = eights(b.begin) % 8;
  const size_t prefix_bar = static_cast<size_t>(eights(b.begin) / 8);
  const long long body_eights = eights(b.end) % 8;
  const size_t body_bar = static_cast<size_t>(eights(b.end) / 8);

  std::string prefix(prefix_bar, ' ');
  if (prefix_eights)
    prefix += std::string(kBeginBlockElements[prefix_eights]);
  // Python: FULL_BLOCK * body_bar_count — build from the 3-byte UTF-8
  // string, NOT a (multi-char) char literal.
  std::string body;
  body.reserve(body_bar * kFullBlock.size());
  for (size_t i = 0; i < body_bar; ++i)
    body += kFullBlock;
  if (body_eights)
    body += std::string(kEndBlockElements[body_eights]);
  // len() in Python counts codepoints; every glyph above is one.
  const size_t prefix_cp = prefix_bar + (prefix_eights > 0 ? 1 : 0);
  const size_t body_cp = body_bar + (body_eights > 0 ? 1 : 0);

  std::string text = prefix;
  // Python: body[len(prefix):] — skip prefix_cp codepoints of body (each
  // glyph is 1 codepoint; skip its UTF-8 byte run).
  size_t skip = 0, skipped = 0;
  while (skipped < prefix_cp && skip < body.size()) {
    unsigned char c = static_cast<unsigned char>(body[skip]);
    skip += (c < 0x80) ? 1 : (c < 0xE0 ? 2 : (c < 0xF0 ? 3 : 4));
    ++skipped;
  }
  text += body.substr(skip);
  text.append(width - body_cp, ' ');

  out.push_back({std::move(text), b.style});
  out.push_back({std::string("\n"), Style{}});
  return out;
}

inline std::pair<size_t, size_t> measure_item(const Bar &b, const Console &,
                                              const Options &opt) {
  // Python __rich_measure__: Measurement(width, width) when set, else
  // Measurement(4, options.max_width).
  const size_t max_w = (opt.width > 0) ? opt.width : 80;
  if (b.width)
    return std::pair<size_t, size_t>{*b.width, *b.width};
  return std::pair<size_t, size_t>{4, max_w};
}

} // namespace rich
