#pragma once
// Port of Python rich.theme.ThemeStack (15.0.0) + the theme context manager.
//
//   ThemeStack   — a stack of style maps (top = most recently pushed),
//                  exactly Python rich.theme.ThemeStack: push_theme merges
//                  {top, **theme.styles} (inherit) or copies theme.styles,
//                  pop_theme drops the top entry (keeping the base), get
//                  searches from the top down.
//                  (Console keeps its own equivalent stack — see
//                  Console::theme_stack_ / push_theme / pop_theme.)
//   ThemeContext — Python Console.theme(...) context manager; the C++ RAII
//                  form is Console::use_theme, which returns ThemeScope.

#include <rich_core.h>
#include <map>
#include <string_view>
#include <vector>

namespace rich {

// Python rich.theme.ThemeStack.
class RICH_EXPORT ThemeStack {
public:
    explicit ThemeStack(const Theme& theme) {
        entries_.push_back(theme.styles());
    }

    // Python ThemeStack.push_theme(theme, inherit=True).
    void push_theme(const Theme& theme, bool inherit = true) {
        if (inherit && !entries_.empty()) {
            auto merged = entries_.back();
            for (const auto& [name, style] : theme.styles())
                merged[name] = style;
            entries_.push_back(std::move(merged));
        } else {
            entries_.push_back(theme.styles());
        }
    }

    // Python ThemeStack.pop_theme: removes the top entry, keeping the base.
    void pop_theme() {
        if (entries_.size() > 1) entries_.pop_back();
    }

    // Python `self.get` (top entry's dict.get, then lower entries).
    const Style* get(std::string_view name) const {
        for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
            const auto f = it->find(std::string(name));
            if (f != it->end()) return &f->second;
        }
        return nullptr;
    }

    const std::map<std::string, Style>& top() const { return entries_.back(); }
    size_t depth() const { return entries_.size(); }

private:
    std::vector<std::map<std::string, Style>> entries_;
};

// Python rich.console Console.theme (context manager) — RAII form:
// `auto ctx = console.use_theme(theme, /*inherit=*/true);`
using ThemeContext = ThemeScope;

}  // namespace rich
