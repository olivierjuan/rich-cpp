// Downstream test: verifies that `find_package(rich CONFIG REQUIRED)`
// resolves through the conan-generated package files and that
// rich::rich_core compiles, links and renders.
#include <rich_core.h>

int main() {
  rich::Console console;
  console.print("[bold green]Conan test OK[/] — rich resolved via "
                "find_package(rich)");
  return 0;
}
