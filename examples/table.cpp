// Counterpart of rich/examples/table.py
#include <rich_core.h>
#include <panel/Align.h>
#include <panel/Table.h>

int main() {
  rich::Console console;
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
  console.print(rich::AnyRenderable(rich::align::Align(
      rich::AnyRenderable(t), rich::align::Justify::Center)));
  return 0;
}
