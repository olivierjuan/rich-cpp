// Counterpart of rich/examples/status.py
#include <rich_core.h>
#include <string>
#include <vector>
#include "example_util.h"

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;
    console.print("");

    std::vector<std::string> tasks;
    for (int n = 1; n <= 10; ++n) tasks.push_back("task " + std::to_string(n));

    // with console.status("[bold green]Working on tasks...")
    auto status = console.status("[bold green]Working on tasks...");
    while (!tasks.empty()) {
        const std::string task = tasks.front();
        tasks.erase(tasks.begin());
        rich_examples::sleep_s(1, args);
        console.log({task + " complete"});
    }
    return 0;
}
