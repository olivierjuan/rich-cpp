// Counterpart of rich/examples/highlighter.py
// Divergence: the C++ Console constructor has no highlighter= option, so the
// RegexHighlighter is applied manually to the markup text and the theme is
// installed with use_theme (RAII scope).
#include <rich_core.h>
#include <map>
#include <string>
#include <highlighter.h>

int main() {
  rich::Console console;
  const char *text =
      "Your email (john@smith.com) is being forwarded to jane@smith.com";
  rich::RegexHighlighter highlighter({R"(?P<email>[\w-]+@([\w-]+\.)+[\w-]+)"},
                                     "example.");
  const std::map<std::string, std::string> theme_defs = {
      {"example.email", "bold magenta"}};
  rich::Theme theme(theme_defs);
  auto scope = console.use_theme(theme);
  auto hl = highlighter(std::string(text));
  console.print(rich::AnyRenderable(std::move(hl)));
  return 0;
}
