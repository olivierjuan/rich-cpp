#pragma once
// Terminal cell-width measurement, Python rich.cells parity.
// Width data is generated from the installed Python rich unicode tables
// (CellTable.h, regen via src/rich-cpp/scripts/cell_table_gen.py).
#include <rich_export.h>
#include "CellTable.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <string_view>

namespace rich::unicode {

// UTF-8 decode one codepoint starting at i; advances i past it.
// Returns U+FFFD on invalid sequences (Python str input never has these).
inline char32_t decode_utf8(std::string_view sv, size_t& i) {
    if (i >= sv.size()) return 0xFFFD;
    unsigned char c0 = static_cast<unsigned char>(sv[i]);
    if (c0 < 0x80) { ++i; return c0; }
    size_t len = ((c0 & 0xE0) == 0xC0) ? 2
               : ((c0 & 0xF0) == 0xE0) ? 3
               : ((c0 & 0xF8) == 0xF0) ? 4 : 0;
    if (len == 0 || i + len > sv.size()) { ++i; return 0xFFFD; }
    char32_t cp = 0;
    switch (len) {
        case 2: cp = c0 & 0x1F; break;
        case 3: cp = c0 & 0x0F; break;
        case 4: cp = c0 & 0x07; break;
    }
    for (size_t k = 1; k < len; ++k) {
        unsigned char ck = static_cast<unsigned char>(sv[i + k]);
        if ((ck & 0xC0) != 0x80) { ++i; return 0xFFFD; }
        cp = (cp << 6) | (ck & 0x3F);
    }
    i += len;
    return cp;
}

// UTF-8 encode one codepoint.
inline void encode_utf8(char32_t cp, std::string& out) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

// Python get_character_cell_size: 0 for control chars, generated table
// lookup (0/1/2), default 1 past the last range.
inline int get_character_cell_size(char32_t cp) {
    if ((cp != 0 && cp < 32) || (cp >= 0x7F && cp < 0xA0)) return 0;
    const auto& table = kWidthRanges;
    if (static_cast<uint32_t>(cp) > table.back().end) return 1;
    size_t lo = 0, hi = table.size() - 1;
    while (lo <= hi) {
        size_t mid = (lo + hi) >> 1;
        if (cp < table[mid].start) {
            if (mid == 0) break;
            hi = mid - 1;
        } else if (cp > table[mid].end) {
            lo = mid + 1;
        } else {
            return table[mid].width;
        }
    }
    return 1;
}

// Number of terminal cells a single character occupies (0, 1 or 2).
inline int character_cell_size(std::string_view utf8_char) {
    size_t i = 0;
    return get_character_cell_size(decode_utf8(utf8_char, i));
}

// Binary search in the sorted narrow-to-wide codepoint table.
inline bool in_narrow_to_wide(char32_t cp) {
    return std::binary_search(kNarrowToWide.begin(), kNarrowToWide.end(),
                              static_cast<uint32_t>(cp));
}

// Python rich.cells.cell_len:
//   - control chars (<0x20, 0x7F-0x9F) contribute 0 cells,
//   - wide East-Asian codepoints contribute 2 (generated table),
//   - U+200D (ZWJ) contributes 0 and leaves last-measured state untouched,
//   - U+FE0F (VS16) contributes 0 but adds 1 cell when the last measured
//     character is in narrow_to_wide, then clears that state.
inline size_t string_cell_len(std::string_view sv) {
    static constexpr char32_t kZWJ = 0x200D;
    static constexpr char32_t kVS16 = 0xFE0F;

    size_t total = 0;
    bool has_last_measured = false;
    char32_t last_measured = 0;

    size_t i = 0;
    while (i < sv.size()) {
        char32_t ch = decode_utf8(sv, i);
        if (ch == kZWJ) continue;
        if (ch == kVS16) {
            if (has_last_measured) {
                if (in_narrow_to_wide(last_measured)) ++total;
                has_last_measured = false;
            }
            continue;
        }
        int w = get_character_cell_size(ch);
        if (w != 0) {
            last_measured = ch;
            has_last_measured = true;
            total += static_cast<size_t>(w);
        }
    }
    return total;
}

// Legacy name kept for compatibility; identical to string_cell_len.
inline size_t string_width(std::string_view sv) { return string_cell_len(sv); }

// Python rich.cells.cell_len / cached_cell_len (cached_cell_len is an
// lru_cache wrapper of cell_len in Python; C++ computes directly — same
// semantics). char_width: single-character cell size (Python
// rich.cells.char_width).
inline size_t cell_len(std::string_view sv) { return string_cell_len(sv); }
inline size_t cached_cell_len(std::string_view sv) { return string_cell_len(sv); }
inline int char_width(std::string_view utf8_char) {
    return character_cell_size(utf8_char);
}

// Python rich.cells.chop_cells: split text so each chunk's cell width is
// <= width (grapheme spans via the width table; zero-cell chars ride along).
inline std::vector<std::string> chop_cells(std::string_view text, size_t width) {
    std::vector<std::string> lines;
    if (width == 0) {
        if (!text.empty()) lines.push_back(std::string(text));
        return lines;
    }
    size_t line_size = 0;   // cells used on the current line
    size_t line_start = 0;  // char offset of the current line
    size_t i = 0;
    while (i < text.size()) {
        size_t j = i;
        char32_t cp = decode_utf8(text, j);
        int w = get_character_cell_size(cp);
        // ZWJ/VS16 are zero-cell for chop purposes (Python split_graphemes
        // treats them as zero-width spans; the width table says 0 anyway).
        if (line_size + static_cast<size_t>(w) > width) {
            lines.push_back(std::string(text.substr(line_start, i - line_start)));
            line_start = i;
            line_size = 0;
        }
        line_size += static_cast<size_t>(w);
        i = j;
    }
    if (line_size)
        lines.push_back(std::string(text.substr(line_start)));
    return lines;
}

// Python cells._is_single_cell_widths: all codepoints in the known
// single-cell ranges (cells.py _SINGLE_CELL_UNICODE_RANGES).
inline bool is_single_cell_widths(std::string_view sv) {
    auto in_range = [](char32_t cp) {
        return (static_cast<uint32_t>(cp) >= 0x20 && cp <= 0x7E) ||
               (cp >= 0xA0 && cp <= 0xAC) || (cp >= 0xAE && cp <= 0x2FF) ||
               (cp >= 0x370 && cp <= 0x482) ||
               (cp >= 0x2500 && cp <= 0x25FC) || (cp >= 0x2800 && cp <= 0x28FF);
    };
    size_t i = 0;
    while (i < sv.size()) {
        size_t j = i;
        if (!in_range(decode_utf8(sv, j))) return false;
        i = j;
    }
    return true;
}

struct CellSpan {
    size_t start, end;  // codepoint indices [start, end)
    int cells;
};

// Python cells.split_graphemes: spans covering every codepoint index,
// (start, end, cell_len) per grapheme; ZWJ folds the next character into
// the previous span; VS16 widens the previous grapheme iff it is in
// narrow_to_wide; zero-width characters attach to the previous span (or
// form a 0-cell span at the start). Returns spans + total cell length.
inline std::pair<std::vector<CellSpan>, size_t>
split_graphemes(std::string_view text) {
    static constexpr char32_t kZWJ = 0x200D;
    static constexpr char32_t kVS16 = 0xFE0F;
    // Codepoint array (byte offset of each index).
    std::vector<char32_t> cps;
    cps.reserve(text.size());
    std::vector<size_t> byte_off;
    byte_off.reserve(text.size());
    size_t i = 0;
    while (i < text.size()) {
        size_t j = i;
        cps.push_back(decode_utf8(text, j));
        byte_off.push_back(i);
        i = j;
    }
    const size_t count = cps.size();
    std::vector<CellSpan> spans;
    spans.reserve(count);
    size_t total = 0;
    size_t index = 0;
    bool has_last = false;
    char32_t last_measured = 0;
    while (index < count) {
        const char32_t ch = cps[index];
        if (ch == kZWJ || ch == kVS16) {
            if (spans.empty()) {
                spans.push_back({index, index + 1, 0});
                ++index;
                continue;
            }
            if (ch == kZWJ) {
                // Fold ZWJ + following character into the previous span.
                index += (index < count - 1) ? 2 : 1;
                spans.back().end = index;
            } else {
                ++index;
                if (has_last) {
                    if (in_narrow_to_wide(last_measured)) {
                        has_last = false;
                        spans.back().cells += 1;
                        total += 1;
                    }
                    spans.back().end = index;
                } else {
                    spans.back().end = index;
                }
            }
            continue;
        }
        const int w = get_character_cell_size(ch);
        if (w != 0) {
            last_measured = ch;
            has_last = true;
            spans.push_back({index, index + 1, w});
            total += static_cast<size_t>(w);
            ++index;
        } else if (!spans.empty()) {
            spans.back().end = index + 1;
            ++index;
        } else {
            spans.push_back({index, index + 1, 0});
            ++index;
        }
    }
    return {std::move(spans), total};
}

namespace {
// Python cells._split_text. text_bytes maps codepoint index -> byte offset.
std::pair<std::string, std::string> split_text_slow(std::string_view text,
                                                     long long cell_position,
                                                     const std::vector<CellSpan>& spans,
                                                     size_t cell_length,
                                                     const std::vector<size_t>& byte_off) {
    const auto at = [&](size_t cp_index) -> size_t {
        return cp_index < byte_off.size() ? byte_off[cp_index] : text.size();
    };
    if (cell_length == 0)
        return {std::string(text), ""};
    const size_t n_spans = spans.size();
    long long offset = static_cast<long long>(
        (static_cast<double>(cell_position) / static_cast<double>(cell_length)) *
        static_cast<double>(n_spans));
    if (offset < 0) offset = 0;
    size_t left_size = 0;
    for (size_t k = 0; k < (offset < n_spans ? static_cast<size_t>(offset) : n_spans); ++k)
        left_size += static_cast<size_t>(spans[k].cells);
    for (;;) {
        if (left_size == static_cast<size_t>(cell_position)) {
            if (offset >= static_cast<long long>(n_spans))
                return {std::string(text), ""};
            const size_t split = at(spans[offset].start);
            return {std::string(text.substr(0, split)),
                    std::string(text.substr(split))};
        }
        if (left_size < static_cast<size_t>(cell_position)) {
            if (offset >= static_cast<long long>(n_spans))
                return {std::string(text), ""};
            const CellSpan& sp = spans[offset];
            if (left_size + static_cast<size_t>(sp.cells) >
                static_cast<size_t>(cell_position))
                return {std::string(text.substr(0, at(sp.start))) + " ",
                        std::string(" ") + std::string(text.substr(at(sp.end)))};
            ++offset;
            left_size += static_cast<size_t>(sp.cells);
        } else {
            const CellSpan& sp = spans[offset - 1];
            if (left_size - static_cast<size_t>(sp.cells) <
                static_cast<size_t>(cell_position))
                return {std::string(text.substr(0, at(sp.start))) + " ",
                        std::string(" ") + std::string(text.substr(at(sp.end)))};
            --offset;
            left_size -= static_cast<size_t>(sp.cells);
        }
    }
}
} // namespace

// Python cells.split_text: split at a cell position; a position inside a
// 2-cell character replaces that character by two spaces (one on each
// side). Fast path when every character is single-cell.
inline std::pair<std::string, std::string> split_text(std::string_view text,
                                                       long long cell_position) {
    if (cell_position <= 0)
        return {"", std::string(text)};
    if (is_single_cell_widths(text)) {
        // Single-cell: cell position == codepoint position (bytes differ
        // for the 2-byte Latin-1 codepoints in the single-cell ranges).
        size_t cp = 0, i = 0;
        while (i < text.size() && cp < static_cast<size_t>(cell_position)) {
            size_t j = i;
            decode_utf8(text, j);
            i = j;
            ++cp;
        }
        return {std::string(text.substr(0, i)), std::string(text.substr(i))};
    }
    auto [spans, cell_length] = split_graphemes(text);
    std::vector<size_t> byte_off;
    byte_off.reserve(spans.size() + 1);
    size_t i = 0;
    while (i < text.size()) {
        size_t j = i;
        decode_utf8(text, j);
        byte_off.push_back(i);
        i = j;
    }
    return split_text_slow(text, cell_position, spans, cell_length, byte_off);
}

// Python cells.set_cell_size: pad or crop with spaces so the string's cell
// size equals total (crop may replace a straddling wide char by a space).
inline std::string set_cell_size(std::string_view text, size_t total) {
    if (is_single_cell_widths(text)) {
        // Count codepoints, not bytes (the single-cell ranges include
        // 2-byte Latin-1 codepoints).
        size_t cps = 0, i = 0;
        while (i < text.size()) {
            size_t j = i;
            decode_utf8(text, j);
            i = j;
            ++cps;
        }
        if (cps < total)
            return std::string(text) + std::string(total - cps, ' ');
        size_t cut = i, n = 0;
        i = 0;
        while (n < total) {
            size_t j = i;
            decode_utf8(text, j);
            i = j;
            ++n;
        }
        return std::string(text.substr(0, i));
    }
    if (total == 0)
        return {};
    const size_t cell_size = string_cell_len(text);
    if (cell_size == total)
        return std::string(text);
    if (cell_size < total)
        return std::string(text) + std::string(total - cell_size, ' ');
    auto [left, right] = split_text(text, static_cast<long long>(total));
    (void)right;
    return left;
}

} // namespace rich::unicode
