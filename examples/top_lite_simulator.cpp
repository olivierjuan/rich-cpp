// Counterpart of rich/examples/top_lite_simulator.py — a lite simulation of
// the top linux command. Infinite loop; --max <s> bounds it, --scale scales
// the tick.
#include <rich_core.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <panel/Table.h>
#include <random>
#include <string>
#include <vector>
#include <box.h>
#include <Live.h>
#include "example_util.h"

struct Process {
    int pid;
    std::string command;
    double cpu_percent;
    long long memory;
    std::chrono::system_clock::time_point start_time;
    int thread_count;
    std::string state;

    std::string memory_str() const {
        if (memory > 1e6)
            return std::to_string(static_cast<long long>(memory / 1e6)) + "M";
        if (memory > 1e3)
            return std::to_string(static_cast<long long>(memory / 1e3)) + "K";
        return std::to_string(memory);
    }

    std::string time_str() const {
        // Python str(now - start_time): "[D day(s), ]HH:MM:SS.ffffff"
        const auto delta = std::chrono::duration_cast<std::chrono::microseconds>(
                               std::chrono::system_clock::now() - start_time)
                               .count();
        const auto us = static_cast<long long>(delta);
        const long long days = us / 86400000000LL;
        long long rem = us % 86400000000LL;
        const long long h = rem / 3600000000LL;
        rem %= 3600000000LL;
        const long long m = rem / 60000000LL;
        rem %= 60000000LL;
        const long long s = rem / 1000000LL;
        const long long frac = rem % 1000000LL;
        char buf[64];
        if (days > 0)
            std::snprintf(buf, sizeof buf, "%lld day%s, %02lld:%02lld:%02lld.%06lld",
                          days, days == 1 ? "" : "s", h, m, s, frac);
        else
            std::snprintf(buf, sizeof buf, "%02lld:%02lld:%02lld.%06lld", h, m, s,
                          frac);
        return buf;
    }
};

static std::mt19937 rng{std::random_device{}()};

static Process generate_process(int pid) {
    Process p;
    p.pid = pid;
    p.command = "Process " + std::to_string(pid);
    p.cpu_percent = std::uniform_real_distribution<double>(0.0, 1.0)(rng) * 20.0;
    const long long base =
        std::uniform_int_distribution<long long>(10, 200)(rng);
    p.memory = base * base * base;
    p.start_time =
        std::chrono::system_clock::now() -
        std::chrono::seconds(std::uniform_int_distribution<long long>(0, 500)(rng) *
                             std::uniform_int_distribution<long long>(0, 500)(rng));
    p.thread_count = std::uniform_int_distribution<int>(1, 32)(rng);
    p.state = std::uniform_int_distribution<int>(0, 10)(rng) < 8 ? "running"
                                                                 : "sleeping";
    return p;
}

static rich::table::Table create_process_table(int height) {
    std::vector<Process> processes;
    for (int pid = 0; pid < height; ++pid) processes.push_back(generate_process(pid));
    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) {
                  return a.cpu_percent > b.cpu_percent;
              });

    rich::table::TableOptions opt;
    opt.box = rich::box::SIMPLE;
    rich::table::Table t(opt);
    for (const char* header :
         {"PID", "Command", "CPU %", "Memory", "Time", "Thread #", "State"})
        t.add_column(header);

    for (const auto& process : processes)
        t.add_row({std::to_string(process.pid),
                   process.command,
                   [&] {
                       char buf[16];
                       std::snprintf(buf, sizeof buf, "%.1f",
                                     process.cpu_percent);
                       return std::string(buf);
                   }(),
                   process.memory_str(),
                   process.time_str(),
                   std::to_string(process.thread_count),
                   process.state});
    return t;
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    // Python: Live(console=console, screen=True, auto_refresh=False) — the
    // console is the (empty) initial renderable; frames are pushed manually.
    rich::live::Live live(rich::AnyRenderable(rich::Group{}),
                          /*refresh_per_second=*/1.0, /*transient=*/false,
                          std::cout, /*width=*/0, /*screen=*/true,
                          /*vertical_overflow=*/"ellipsis",
                          /*auto_refresh=*/false);
    live.start();

    // --max N bounds the Python infinite loop; --scale scales the 1 s tick.
    const double tick = 1.0;
    long iterations = 0;
    const long max_iterations =
        args.max.count() > 0
            ? static_cast<long>(
                  static_cast<double>(args.max.count()) / 1000.0 / args.scale)
            : -1;
    for (;; ++iterations) {
        const int height =
            console.height() > 4 ? static_cast<int>(console.height()) - 4 : 25;
        live.update_renderable(
            rich::AnyRenderable(create_process_table(height)), /*redraw=*/true);
        if (max_iterations >= 0 && iterations + 1 >= max_iterations) break;
        rich_examples::sleep_s(tick, args);
    }
    live.stop();
    return 0;
}
