// Counterpart of rich/examples/table_movie.py — a table built step by step
// inside a Live display (same as table_movie.py but using Live to update).
#include <rich_core.h>
#include <memory>
#include <optional>
#include <array>
#include <panel/Align.h>
#include <panel/Table.h>
#include <string>
#include <vector>
#include <box.h>
#include <Live.h>
#include "example_util.h"

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    static const std::vector<std::array<std::string, 5>> TABLE_DATA = {
        {{"May 25, 1977", "Star Wars Ep. [b]IV[/]: [i]A New Hope",
          "$11,000,000", "$1,554,475", "$775,398,007"}},
        {{"May 21, 1980", "Star Wars Ep. [b]V[/]: [i]The Empire Strikes Back",
          "$23,000,000", "$4,910,483", "$547,969,004"}},
        {{"May 25, 1983", "Star Wars Ep. [b]VI[/b]: [i]Return of the Jedi",
          "$32,500,000", "$23,019,618", "$475,106,177"}},
        {{"May 19, 1999", "Star Wars Ep. [b]I[/b]: [i]The phantom Menace",
          "$115,000,000", "$64,810,870", "$1,027,044,677"}},
        {{"May 16, 2002", "Star Wars Ep. [b]II[/b]: [i]Attack of the Clones",
          "$115,000,000", "$80,027,814", "$656,695,615"}},
        {{"May 19, 2005", "Star Wars Ep. [b]III[/b]: [i]Revenge of the Sith",
          "$115,500,000", "$380,270,577", "$848,998,877"}},
    };

    auto table = std::make_shared<rich::table::Table>();
    table->options().show_footer = false;
    // table_centered = Align.center(table) — the table is shared through
    // LiveRef so in-place updates show up in the Live display.
    auto table_centered = rich::AnyRenderable(rich::align::Align(
        rich::AnyRenderable(
            rich_examples::LiveRef<rich::table::Table>{table}),
        rich::align::Justify::Center));

    console.control(rich::Control::clear());

    rich::live::Live live(table_centered, 20.0);
    live.start();

    const double beat_time = 0.04;
    auto beat = [&](int length) {
        rich_examples::sleep_s(length * beat_time, args);
    };

    table->add_column(rich::table::ColumnOptions{
        .header = "Release Date", .no_wrap = true});
    beat(10);
    // Python: add_column("Title", Text.from_markup("[b]Total", justify="right"))
    table->add_column(rich::table::ColumnOptions{
        .header = "[b]Total", .justify = rich::table::Justify::Right});
    beat(10);
    table->add_column(rich::table::ColumnOptions{
        .header = "Budget", .footer = "[u]$412,000,000", .no_wrap = true});
    beat(10);
    table->add_column(rich::table::ColumnOptions{
        .header = "Opening Weekend", .footer = "[u]$577,703,455",
        .no_wrap = true});
    beat(10);
    table->add_column(rich::table::ColumnOptions{
        .header = "Box Office", .footer = "[u]$4,331,212,357",
        .no_wrap = true});
    beat(10);
    table->options().title = "Star Wars Box Office";
    beat(10);
    table->options().title =
        "[not italic]:popcorn:[/] Star Wars Box Office [not italic]:popcorn:[/]";
    beat(10);
    table->options().caption = "Made with Rich";
    beat(10);
    table->options().caption = "Made with [b]Rich[/b]";
    beat(10);
    table->options().caption = "Made with [b magenta not dim]Rich[/]";
    beat(10);
    for (const auto& row : TABLE_DATA) {
        table->add_row({row[0], row[1], row[2], row[3], row[4]});
        beat(10);
    }
    table->options().show_footer = true;
    beat(10);

    // table_width = console.measure(table).maximum (assigned, never read).
    table->columns()[2].justify = rich::table::Justify::Right;
    beat(10);
    table->columns()[3].justify = rich::table::Justify::Right;
    beat(10);
    table->columns()[4].justify = rich::table::Justify::Right;
    beat(10);
    table->columns()[2].header_style = "bold red";
    beat(10);
    table->columns()[3].header_style = "bold green";
    beat(10);
    table->columns()[4].header_style = "bold blue";
    beat(10);
    table->columns()[2].style = "red";
    beat(10);
    table->columns()[3].style = "green";
    beat(10);
    table->columns()[4].style = "blue";
    beat(10);
    table->columns()[0].style = "cyan";
    table->columns()[0].header_style = "bold cyan";
    beat(10);
    table->columns()[1].style = "magenta";
    table->columns()[1].header_style = "bold magenta";
    beat(10);
    table->columns()[2].footer_style = "bright_red";
    beat(10);
    table->columns()[3].footer_style = "bright_green";
    beat(10);
    table->columns()[4].footer_style = "bright_blue";
    beat(10);
    table->row_styles({rich::Style{}, rich::parse_style_def("dim")});
    beat(10);
    table->options().border_style = "bright_yellow";
    beat(10);
    for (auto box_style : {rich::box::SQUARE,   rich::box::MINIMAL,
                           rich::box::SIMPLE,   rich::box::SIMPLE_HEAD}) {
        table->options().box = box_style;
        beat(10);
    }
    table->options().pad_edge = false;
    beat(10);

    const int original_width =
        table->measure(console, rich::Options{.width = console.active_width()})
            .second;
    const int width = console.width();

    for (int w = original_width; w < width; w += 2) {
        table->options().width = static_cast<size_t>(w);
        beat(1);
    }
    for (int w = width; w > original_width; w -= 2) {
        table->options().width = static_cast<size_t>(w);
        beat(1);
    }
    for (int w = original_width; w > 90; w -= 2) {
        table->options().width = static_cast<size_t>(w);
        beat(1);
    }
    for (int w = 90; w <= original_width; w += 2) {
        table->options().width = static_cast<size_t>(w);
        beat(1);
    }
    table->options().width = std::nullopt;
    beat(2);

    live.stop();
    return 0;
}
