// Counterpart of rich/examples/export.py
#include <rich_core.h>
#include <fstream>
#include <panel/Align.h>
#include <panel/Table.h>

static void print_table(rich::Console& console) {
    rich::table::Table t("Star Wars Movies");
    t.add_column(rich::table::ColumnOptions{
        .header = "Released", .style = "cyan", .no_wrap = true});
    t.add_column(rich::table::ColumnOptions{.header = "Title", .style = "magenta"});
    t.add_column(rich::table::ColumnOptions{
        .header = "Box Office", .justify = rich::table::Justify::Right,
        .style = "green"});
    t.add_row({"Dec 20, 2019", "Star Wars: The Rise of Skywalker", "$952,110,690"});
    t.add_row({"May 25, 2018", "Solo: A Star Wars Story", "$393,151,347"});
    t.add_row({"Dec 15, 2017", "Star Wars Ep. V111: The Last Jedi", "$1,332,539,889"});
    t.add_row({"Dec 16, 2016", "Rogue One: A Star Wars Story", "$1,332,439,889"});
    console.print(rich::AnyRenderable(std::move(t)));
}

int main() {
    rich::Console console(std::cout, rich::ConsoleOptions{.record = true});

    // Prints table
    print_table(console);

    // Get console output as text
    const char* file1 = "table_export_plaintext.txt";
    {
        std::ofstream f(file1);
        f << console.export_text();
    }
    console.print("Exported console output as plain text to "
                  "(table_export_plaintext.txt)");

    // Calling print_table again because console output buffer
    // is flushed once export function is called
    print_table(console);

    // Get console output as html (clear=False keeps the buffer)
    const char* file2 = "table_export_html.html";
    {
        std::ofstream f(file2);
        f << console.export_html(/*inline_styles=*/false, nullptr, /*clear=*/false);
    }
    console.print("Exported console output as html to "
                  "(table_export_html.html)");

    // Export text output
    console.save_text("table_export_plaintext2.txt", /*clear=*/false);
    console.print("Exported console output as plain text to "
                  "(table_export_plaintext2.txt)");

    // Export html output
    console.save_html("table_export_html2.html");
    console.print("Exported console output as html to "
                  "(table_export_html2.html)");
    return 0;
}
