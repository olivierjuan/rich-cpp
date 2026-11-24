#pragma once
// Emoji shortcode replacement (port of Python Rich's rich.emoji / _emoji_replace).
//
// Python semantics (_emoji_replace.py, regex `:(\S*?)(?:(?:\-)(emoji|text))?:`):
//   - `:name:` -> table lookup of name.lowercase(); unknown codes are left verbatim.
//   - A `-emoji` / `-text` suffix before the closing colon selects the variant
//     and appends U+FE0F / U+FE0E to the matched emoji.
//   - The name part stops at the first closing ':' (no whitespace allowed inside).
// The table lives in the generated EmojiTable.h (Python-parity, 3608 entries).
#include <rich_core.h>
#include "EmojiTable.h"

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace rich::emoji {

// Binary search by shortcode; returns nullptr when absent.
inline const char* lookup(std::string_view name) {
    size_t lo = 0, hi = kEmojiTable.size();
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        std::string_view mid_name = kEmojiTable[mid].name;
        if (mid_name < name) lo = mid + 1;
        else if (mid_name > name) hi = mid;
        else return kEmojiTable[mid].value;
    }
    return nullptr;
}

// Python rich.emoji.NoEmoji (exception, raised by the Emoji constructor when
// the name is not in the table).
struct NoEmoji : std::runtime_error {
    explicit NoEmoji(std::string name)
        : std::runtime_error("No emoji called '" + name + "'") {}
};

// Python rich.emoji.Emoji(name, style="none", variant=None): a single emoji
// character. The name is looked up verbatim (case-sensitive — unlike
// replace(), which lowercases); variant "text" appends U+FE0E, "emoji"
// appends U+FE0F, any other value appends nothing.
struct Emoji {
    std::string name;
    std::string style_name{"none"};  // Python default "none"
    std::string variant;             // "", "text", "emoji"
    std::string char_utf8;           // resolved glyph (+ variant selector)

    Emoji(std::string name, std::string style = "none", std::string variant = "")
        : name(std::move(name)), style_name(std::move(style)), variant(std::move(variant)) {
        const char* value = lookup(this->name);
        if (value == nullptr) throw NoEmoji(this->name);
        char_utf8 = value;
        if (this->variant == "text")
            char_utf8 += "\xEF\xB8\x8E";  // U+FE0E
        else if (this->variant == "emoji")
            char_utf8 += "\xEF\xB8\x8F";  // U+FE0F
    }
};
inline std::vector<rich::Segment> render_item(const Emoji& e, const rich::Console& con,
                                              const rich::Options&) {
    // Python __rich_console__: yield Segment(self._char, console.get_style(self.style))
    return {rich::Segment{e.char_utf8, con.get_style(e.style_name, "")}};
}
inline std::pair<size_t, size_t> measure_item(const Emoji& e, const rich::Console&,
                                              const rich::Options& opt) {
    // Python: Emoji has no __rich_measure__ -> Measurement(0, options.max_width).
    (void)e;
    const size_t max_w = (opt.width > 0) ? opt.width : 80;
    return {0, max_w};
}

// Python _emoji_replace(text, default_variant): replace known :shortcode:
// tokens, leave the rest of the text (including unknown codes)
// byte-for-byte unchanged. default_variant ("text"/"emoji", empty = none)
// appends U+FE0E/U+FE0F to codes without an explicit -text/-emoji suffix.
inline std::string replace(std::string_view text,
                           std::string_view default_variant = "") {
    static constexpr std::string_view kVariantEmoji = "\xEF\xB8\x8F"; // U+FE0F
    static constexpr std::string_view kVariantText  = "\xEF\xB8\x8E"; // U+FE0E
    const std::string_view default_code =
        default_variant == "text"   ? kVariantText
        : default_variant == "emoji" ? kVariantEmoji
                                     : std::string_view{};

    std::string out;
    out.reserve(text.size());
    size_t pos = 0;
    while (pos < text.size()) {
        size_t colon = text.find(':', pos);
        if (colon == std::string_view::npos) {
            out.append(text.substr(pos));
            break;
        }
        // Scan to the first closing ':' (name must be whitespace-free).
        size_t end = colon + 1;
        bool whitespace = false;
        while (end < text.size() && text[end] != ':') {
            unsigned char c = static_cast<unsigned char>(text[end]);
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') {
                whitespace = true;
                break;
            }
            ++end;
        }
        if (whitespace || end == text.size()) {
            // No closing colon (or whitespace inside): copy up to and past ':'.
            out.append(text.substr(pos, colon - pos + 1));
            pos = colon + 1;
            continue;
        }
        std::string_view body = text.substr(colon + 1, end - colon - 1);
        std::string_view variant;
        if (body.size() >= 6 && body.substr(body.size() - 6) == "-emoji") {
            variant = kVariantEmoji;
            body.remove_suffix(6);
        } else if (body.size() >= 5 && body.substr(body.size() - 5) == "-text") {
            variant = kVariantText;
            body.remove_suffix(5);
        } else {
            variant = default_code;  // Python get_variant(variant, default)
        }
        // Python lowercases the name before lookup (ASCII shortcodes only).
        std::string name(body);
        for (char& c : name)
            if (c >= 'A' && c <= 'Z') c += 32;
        const char* value = lookup(name);
        if (value != nullptr) {
            out.append(text.substr(pos, colon - pos)); // text before the code
            out += value;
            out += variant;
            pos = end + 1;
        } else {
            // Unknown code: Python consumes ":code:" verbatim and resumes
            // after the closing colon.
            out.append(text.substr(pos, end - pos + 1));
            pos = end + 1;
        }
    }
    return out;
}

} // namespace rich::emoji
