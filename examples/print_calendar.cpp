// Counterpart of rich/examples/print_calendar.py — a yearly calendar built
// from Tables and Columns.
// Usage: print_calendar YEAR
#include <rich_core.h>
#include <iostream>
#include <panel/Align.h>
#include <panel/Columns.h>
#include <string>
#include <vector>
#include <panel/Panel.h>
#include <panel/Table.h>
#include <box.h>

static const char* const month_names[] = {"January",   "February", "March",
                                          "April",     "May",      "June",
                                          "July",      "August",   "September",
                                          "October",   "November", "December"};

int main(int argc, char** argv) {
    int year = 0;
    if (argc >= 2) {
        try {
            year = std::stoi(argv[1]);
        } catch (const std::exception&) {
        }
    }
    if (year <= 0) {
        std::cout << "Usage: print_calendar YEAR" << std::endl;
        return 1;
    }
    rich::Console console;

    std::tm today{};
    const std::time_t now = std::time(nullptr);
#ifdef _WIN32
    localtime_s(&today, &now);
#else
    localtime_r(&now, &today);
#endif
    const int today_year = today.tm_year + 1900;
    const int today_month = today.tm_mon + 1;
    const int today_day = today.tm_mday;

    std::vector<rich::AnyRenderable> tables;
    for (int month = 1; month <= 12; ++month) {
        rich::table::TableOptions opt;
        opt.title = std::string(month_names[month - 1]) + " " + std::to_string(year);
        opt.style = "green";
        opt.box = rich::box::SIMPLE_HEAVY;
        opt.show_edge = true;  // Python default (no show_edge=False here)
        opt.padding_top = opt.padding_right = opt.padding_bottom = opt.padding_left = 0;
        rich::table::Table t(opt);
        static const char* const day_names[] = {"Mon", "Tue", "Wed", "Thu",
                                                "Fri", "Sat", "Sun"};
        for (const char* name : day_names) {
            t.add_column(rich::table::ColumnOptions{
                .header = name, .justify = rich::table::Justify::Right});
        }

        // Weekday / month length via the platform calendar (mktime):
        // start_index Monday == 0, ndays = days in the month.
        std::tm first_d{};
        first_d.tm_year = year - 1900;
        first_d.tm_mon = month - 1;
        first_d.tm_mday = 1;
        std::mktime(&first_d);
        const int start_index = (first_d.tm_wday + 6) % 7; // Monday == 0
        std::tm last_d = first_d;
        last_d.tm_mday = 31; // normalized to the month length
        std::mktime(&last_d);
        const int ndays = last_d.tm_mday;

        const int rows = (start_index + ndays + 6) / 7;
        for (int r = 0; r < rows; ++r) {
            std::vector<std::string> cells;
            for (int c = 0; c < 7; ++c) {
                const int day = r * 7 + c - start_index + 1;
                std::string markup;
                if (day >= 1 && day <= ndays) {
                    markup = (c >= 5)
                                 ? "[blue]" + std::to_string(day) + "[/blue]"
                                 : "[magenta]" + std::to_string(day) + "[/magenta]";
                    if (day == today_day && month == today_month &&
                        year == today_year)
                        markup = "[white on dark_red]" + std::to_string(day) +
                                 "[/white on dark_red]";
                }
                cells.push_back(std::move(markup));
            }
            t.add_row(std::move(cells));
        }
        tables.push_back(rich::AnyRenderable(rich::align::Align(
            rich::AnyRenderable(std::move(t)), rich::align::Justify::Center)));
    }

    rich::decorator::Columns columns(
        tables, rich::decorator::Columns::Options{
                    .pad_top = 1, .pad_right = 1, .pad_bottom = 1, .pad_left = 1,
                    .expand = true});
    console.rule(std::to_string(year));
    console.print("");
    console.print(rich::AnyRenderable(std::move(columns)));
    console.rule(std::to_string(year));
    return 0;
}
