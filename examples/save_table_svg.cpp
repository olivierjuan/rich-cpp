// Counterpart of rich/examples/save_table_svg.py
// Divergence: no webbrowser equivalent — the path is printed only.
#include <rich_core.h>
#include <filesystem>
#include <panel/Align.h>
#include <panel/Table.h>

int main() {
  rich::table::Table t("Star Wars Movies");
  t.add_column(rich::table::ColumnOptions{
      .header = "Released", .style = "cyan", .no_wrap = true});
  t.add_column(
      rich::table::ColumnOptions{.header = "Title", .style = "magenta"});
  t.add_column(
      rich::table::ColumnOptions{.header = "Box Office",
                                 .justify = rich::table::Justify::Right,
                                 .style = "green"});
  t.add_row({"Dec 20 2019", "A Star Wars Story", "534,801,908"});
  t.add_row({"May 25 2018", "Solo: A Star Wars Story", "393,151,347"});
  t.add_row({"Dec 15 2017", "Star Wars VIII: The Last Jedi", "620,156,242"});
  t.add_row({"Dec 16 2016", "Rogue One: A Star Wars Story", "532,177,324"});

  rich::Console console(std::cout, rich::ConsoleOptions{.record = true});
  console.print(rich::AnyRenderable(rich::align::Align(
      rich::AnyRenderable(t), rich::align::Justify::Center)));

  std::filesystem::path path = "table.svg";
  path = std::filesystem::absolute(path);
  console.save_svg(path.string(), /*clear=*/true, "save_table_svg.py");
  console.print(std::string("Saved to (") + path.string() + ")");
  return 0;
}
