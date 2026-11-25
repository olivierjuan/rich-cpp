// Counterpart of rich/examples/link.py
#include <rich_core.h>

int main() {
  rich::Console console;
  console.print("If your terminal supports links, the following text should be "
                "clickable:");
  console.print("[link=https://www.willmcgugan.com][i]Visit [red]my[/red][/i] "
                "[yellow]Blog[/]");
  return 0;
}
