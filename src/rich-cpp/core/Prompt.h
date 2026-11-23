#pragma once
// Port of rich.prompt (rich 15.0.0): PromptBase/Prompt/IntPrompt/FloatPrompt/
// Confirm + PromptError/InvalidResponse. Semantics from prompt.py:
//  - make_prompt: base prompt markup styled "prompt" (Text.from_markup with
//    style="prompt"); literal "[a/b/c]" span styled "prompt.choices";
//    "(<default>)" span styled "prompt.default"; suffix ": " base-styled.
//  - __call__ loop: print prompt (end=""), read a line; empty line with a
//    default returns the default; process_response failure prints the error
//    (markup) and re-prompts.
//  - Python's input() EOFError maps to std::runtime_error("EOFError").
// Documented divergences (oracle avoids them): int() rejects underscores
// ("1_0") and >64-bit magnitudes; float() rejects underscores; Python's
// isinstance(default, (str, response_type)) cross-type default quirk is not
// modelled (defaults are typed per class).
#include <rich_core.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

namespace rich::prompt {

// rich.prompt.PromptError
class PromptError : public std::runtime_error {
public:
    explicit PromptError(std::string message)
        : std::runtime_error(std::move(message)) {}
};

// rich.prompt.InvalidResponse — `message` is markup; the console prints it
// (markup=True) when a response fails validation.
class InvalidResponse : public PromptError {
public:
    // The base must COPY the message: moving it first would leave the
    // member bound to an empty parameter.
    explicit InvalidResponse(std::string message)
        : PromptError(message), message(std::move(message)) {}
    std::string message;
};

// PromptBase.__init__ / ask() keyword options.
struct Options {
    bool password = false;
    std::vector<std::string> choices;  // empty = none (Confirm defaults to y/n)
    bool case_sensitive = true;
    bool show_default = true;
    bool show_choices = true;
};

namespace detail {

// Shortest round-tripping decimal repr of a finite double, byte-exact to
// Python repr()/str() (verified by fuzz over ~100k doubles incl. exact
// midpoints). Scientific when the order of magnitude e satisfies e >= 16 or
// e <= -5; exponent zero-padded to 2 digits.
inline std::string float_repr(double x) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x < 0 ? "-inf" : "inf";
    if (x == 0.0) return std::signbit(x) ? "-0.0" : "0.0";
    // value = 0.<digits> with the decimal point after `point` digits
    auto dec_from_digits = [](const std::string& d, int point) {
        std::string s;
        if (point <= 0) {
            s = "0.";
            for (int z = 0; z < -point; ++z) s += '0';
            s += d;
        } else if (point >= (int)d.size()) {
            s = d;
            for (int z = 0; z < point - (int)d.size(); ++z) s += '0';
            s += ".0";
        } else {
            s = d.substr(0, point);
            s += '.';
            s += d.substr(point);
        }
        return s;
    };
    const bool neg = std::signbit(x);
    x = std::fabs(x); // sign handled separately; round-trip checks need |x|
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", x);
    std::string s(buf);
    std::string digits;
    int point = 0;
    {
        size_t i = 0;
        bool seen_dot = false;
        while (i < s.size() && (s[i] != 'e' && s[i] != 'E')) {
            if (s[i] == '.') seen_dot = true;
            else if (seen_dot) {
                // zeros after the decimal point before the first
                // significant digit carry the position
                if (digits.empty() && s[i] == '0') point--;
                else digits += s[i];
            }
            // pre-decimal zeros carry no value until the first
            // significant digit is seen
            else if (s[i] != '0' || !digits.empty()) { digits += s[i]; point++; }
            ++i;
        }
        if (i < s.size()) {
            const int sign = s[i + 1] == '-' ? -1 : 1;
            size_t j = (s[i + 1] == '+' || s[i + 1] == '-') ? i + 2 : i + 1;
            int exp = 0;
            for (; j < s.size(); ++j) exp = exp * 10 + (s[j] - '0');
            point += sign * exp;
        }
    }
    // Shortest decimal that round-trips: for each length L, test the
    // L-digit truncation (floor) and the L-digit truncation + 1 (ceil,
    // with carry) — the shortest form is not always a raw prefix (1e23
    // expands as 9.9999999999999992e+22). Full length always works.
    struct Cand { std::string dig; int pt; };
    auto cand_ok = [&](const Cand& c) {
        return !c.dig.empty() && c.dig[0] != '0' &&
               std::strtod(dec_from_digits(c.dig, c.pt).c_str(), nullptr) == x;
    };
    std::string best = digits;
    int best_pt = point;
    bool found = false;
    for (size_t len = 1; len <= digits.size() && !found; ++len) {
        long long d = 0;
        for (size_t c = 0; c < len; ++c) d = d * 10 + (digits[c] - '0');
        const Cand floor{std::to_string(d), point};
        // ceil: d+1 — carry extending the digit count shifts the point
        // (value = int * 10^(pt - len) must stay unchanged)
        const std::string up = std::to_string(d + 1);
        const Cand ceil{up, point + (int)up.size() - (int)len};
        const bool fok = cand_ok(floor), cok = cand_ok(ceil);
        if (!fok && !cok) continue;
        if (fok && cok) {
            // Tie: both candidates' rounding intervals contain x. Pick the
            // one nearer the exact binary value: 34-significant-digit
            // expansion of x vs the midpoint F + 0.5, both scaled to 34
            // digits at the shared decimal point (x lies in [F, F+1) at
            // that point). Exact midpoint -> round-half-to-even (the
            // candidate with the even last digit).
            char buf34[64];
            std::snprintf(buf34, sizeof buf34, "%.34g", x);
            std::string t(buf34);
            if (t[0] == '-') t = t.substr(1);
            std::string d34;
            {
                size_t i = 0;
                bool dot = false;
                while (i < t.size() && t[i] != 'e' && t[i] != 'E') {
                    if (t[i] == '.') dot = true;
                    else if (dot) {
                        if (!(d34.empty() && t[i] == '0')) d34 += t[i];
                    } else if (t[i] != '0' || !d34.empty()) d34 += t[i];
                    ++i;
                }
            }
            while (d34.size() < 34) d34 += '0';
            d34 = d34.substr(0, 34);
            std::string mid = floor.dig + "5";
            while (mid.size() < 34) mid += '0';
            bool pick_floor;
            if (d34 == mid)
                pick_floor = ((floor.dig.back() - '0') % 2 == 0);
            else
                pick_floor = d34 < mid;
            if (pick_floor) { best = floor.dig; best_pt = floor.pt; }
            else { best = ceil.dig; best_pt = ceil.pt; }
            found = true;
        } else if (fok) {
            best = floor.dig;
            best_pt = floor.pt;
            found = true;
        } else {
            best = ceil.dig;
            best_pt = ceil.pt;
            found = true;
        }
    }
    // Python switches to scientific notation at order of magnitude e =
    // point - 1 with e >= 16 or e <= -5 (i.e. point >= 17 / point <= -4).
    const int e = best_pt - 1;
    const bool sci = e >= 16 || e <= -5;
    std::string out;
    if (neg) out += '-';
    if (sci) {
        std::string sig = best;
        while (sig.size() > 1 && sig.back() == '0') sig.pop_back();
        out += sig[0];
        if (sig.size() > 1) {
            out += '.';
            out += sig.substr(1);
        }
        out += e < 0 ? "e-" : "e+";
        const int ae = e < 0 ? -e : e;
        char eb[8];
        std::snprintf(eb, sizeof eb, "%d", ae);
        std::string es(eb);
        while ((int)es.size() < 2) es = "0" + es;
        out += es;
    } else {
        out += dec_from_digits(best, best_pt);
    }
    return out;
}

inline std::string lower(std::string v) {
    for (auto& c : v)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return v;
}

inline std::string strip(std::string v) {
    size_t b = 0, e = v.size();
    while (b < e && (v[b] == ' ' || v[b] == '\t' || v[b] == '\n' || v[b] == '\r' ||
                     v[b] == '\v' || v[b] == '\f'))
        ++b;
    while (e > b && (v[e - 1] == ' ' || v[e - 1] == '\t' || v[e - 1] == '\n' ||
                     v[e - 1] == '\r' || v[e - 1] == '\v' || v[e - 1] == '\f'))
        --e;
    return v.substr(b, e - b);
}

// PromptBase.render_default: "(<default>)"; Confirm renders "(y)"/"(n)"
// from its choices instead of True/False.
inline std::string render_default(bool is_confirm, const std::string& text,
                                  const std::vector<std::string>& choices) {
    if (is_confirm)
        return std::string("(") + (text == "True" ? choices[0] : choices[1]) + ")";
    return "(" + text + ")";
}

// PromptBase.make_prompt as console markup. The base prompt is parsed as
// markup with the whole text styled "prompt" (Text.from_markup(prompt,
// style="prompt")); the choices and default spans nest inside it and inherit
// the base style, like Python's Text base + spans. An empty
// `default_display` means no default (or show_default=False).
inline std::string make_prompt_markup(const std::string& prompt_text,
                                      const Options& opts,
                                      const std::string& default_display) {
    std::string out = "[prompt]";
    out += prompt_text;
    if (opts.show_choices && !opts.choices.empty()) {
        std::string joined;
        for (size_t i = 0; i < opts.choices.size(); ++i) {
            if (i) joined += "/";
            joined += opts.choices[i];
        }
        out += " [prompt.choices]";
        out += rich::markup_escape("[" + joined + "]");
        out += "[/prompt.choices]";
    }
    if (!default_display.empty()) {
        out += " [prompt.default]";
        out += rich::markup_escape(default_display);
        out += "[/prompt.default]";
    }
    out += ": [/prompt]";
    return out;
}

// PromptBase.__call__ loop: print the prompt (end=""), read one line; an
// immediate EOF raises std::runtime_error("EOFError") (Python's input()
// EOFError); an empty line with a default returns the default; a
// process_response failure (InvalidResponse) is printed as markup and the
// loop re-prompts.
template <typename T, typename Process>
T ask_loop(Console& con, const std::string& prompt_text, const Options& opts,
           bool has_default, const std::string& default_display,
           T default_value, Process process) {
    while (true) {
        const std::string markup =
            make_prompt_markup(prompt_text, opts, default_display);
        bool eof = false;
        const std::string value =
            con.input(markup, /*markup=*/true, opts.password, &eof);
        if (eof) throw std::runtime_error("EOFError");
        if (value.empty() && has_default) return default_value;
        try {
            return process(value);
        } catch (const InvalidResponse& err) {
            // on_validate_error: console.print(error, markup=True)
            con.print(err.message);
        }
    }
}

// PromptBase.check_choice
inline bool check_choice(const std::string& stripped_value,
                         const Options& opts) {
    if (opts.case_sensitive) {
        for (const auto& choice : opts.choices)
            if (stripped_value == choice) return true;
        return false;
    }
    const std::string v = lower(stripped_value);
    for (const auto& choice : opts.choices)
        if (v == lower(choice)) return true;
    return false;
}

}  // namespace detail

// rich.prompt.Prompt — returns a str.
struct Prompt {
    static std::string ask(Console& con, std::string_view prompt_text,
                           Options opts = {},
                           std::optional<std::string> def = std::nullopt) {
        auto process = [&opts](const std::string& raw) {
            std::string value = detail::strip(raw);
            if (!opts.choices.empty()) {
                if (!detail::check_choice(value, opts))
                    throw InvalidResponse(
                        "[prompt.invalid.choice]Please select one of the "
                        "available options");
                if (!opts.case_sensitive) {
                    // return the original choice, not the lower case version
                    const std::string v = detail::lower(value);
                    for (const auto& choice : opts.choices)
                        if (detail::lower(choice) == v) { value = choice; break; }
                }
            }
            return value;
        };
        std::string display;
        if (def && opts.show_default) display = detail::render_default(false, *def, {});
        return detail::ask_loop<std::string>(
            con, std::string(prompt_text), opts, def.has_value(), display,
            def.value_or(std::string()), process);
    }
};

// rich.prompt.IntPrompt — returns an int (int64; Python ints are unbounded).
struct IntPrompt {
    static long long ask(Console& con, std::string_view prompt_text,
                         Options opts = {},
                         std::optional<long long> def = std::nullopt) {
        auto process = [&opts](const std::string& raw) {
            const std::string value = detail::strip(raw);
            long long result;
            try {
                size_t pos = 0;
                result = std::stoll(value, &pos);
                if (pos != value.size())
                    throw InvalidResponse(
                        "[prompt.invalid]Please enter a valid integer number");
            } catch (const std::out_of_range&) {
                throw InvalidResponse(
                    "[prompt.invalid]Please enter a valid integer number");
            } catch (const std::invalid_argument&) {
                throw InvalidResponse(
                    "[prompt.invalid]Please enter a valid integer number");
            }
            if (!opts.choices.empty()) {
                if (!detail::check_choice(value, opts))
                    throw InvalidResponse(
                        "[prompt.invalid.choice]Please select one of the "
                        "available options");
                if (!opts.case_sensitive) {
                    const std::string v = detail::lower(value);
                    for (const auto& choice : opts.choices)
                        if (detail::lower(choice) == v) {
                            result = std::stoll(choice);
                            break;
                        }
                }
            }
            return result;
        };
        std::string display;
        if (def && opts.show_default)
            display = detail::render_default(false, std::to_string(*def), {});
        return detail::ask_loop<long long>(
            con, std::string(prompt_text), opts, def.has_value(), display,
            def.value_or(0LL), process);
    }
};

// rich.prompt.FloatPrompt — returns a float.
struct FloatPrompt {
    static double ask(Console& con, std::string_view prompt_text,
                      Options opts = {},
                      std::optional<double> def = std::nullopt) {
        auto process = [&opts](const std::string& raw) {
            const std::string value = detail::strip(raw);
            double result;
            try {
                size_t pos = 0;
                result = std::stod(value, &pos);
                if (pos != value.size())
                    throw InvalidResponse("[prompt.invalid]Please enter a number");
            } catch (const std::out_of_range&) {
                throw InvalidResponse("[prompt.invalid]Please enter a number");
            } catch (const std::invalid_argument&) {
                throw InvalidResponse("[prompt.invalid]Please enter a number");
            }
            if (!opts.choices.empty()) {
                if (!detail::check_choice(value, opts))
                    throw InvalidResponse(
                        "[prompt.invalid.choice]Please select one of the "
                        "available options");
                if (!opts.case_sensitive) {
                    const std::string v = detail::lower(value);
                    for (const auto& choice : opts.choices)
                        if (detail::lower(choice) == v) {
                            result = std::stod(choice);
                            break;
                        }
                }
            }
            return result;
        };
        std::string display;
        if (def && opts.show_default)
            display = detail::render_default(false, detail::float_repr(*def), {});
        return detail::ask_loop<double>(
            con, std::string(prompt_text), opts, def.has_value(), display,
            def.value_or(0.0), process);
    }
};

// rich.prompt.Confirm — yes/no returning a bool.
struct Confirm {
    static bool ask(Console& con, std::string_view prompt_text,
                    Options opts = {}, std::optional<bool> def = std::nullopt) {
        if (opts.choices.empty()) opts.choices = {"y", "n"};
        auto process = [&opts](const std::string& raw) {
            const std::string value = detail::lower(detail::strip(raw));
            for (const auto& choice : opts.choices)
                if (value == choice) return value == opts.choices[0];
            throw InvalidResponse("[prompt.invalid]Please enter Y or N");
        };
        std::string display;
        if (def && opts.show_default)
            display = detail::render_default(true, *def ? "True" : "False",
                                             opts.choices);
        return detail::ask_loop<bool>(con, std::string(prompt_text), opts,
                                      def.has_value(), display,
                                      def.value_or(false), process);
    }
};

}  // namespace rich::prompt
