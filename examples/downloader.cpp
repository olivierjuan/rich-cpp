// Counterpart of rich/examples/downloader.py — demonstrates Rich progress
// bars with concurrent downloads.
// Divergences:
//   - no network: the "URLs" are local source file paths, copied (4 threads,
//     32 KiB chunks) to ./<basename>; the task total is the file size;
//   - {task.fields[filename]} is not supported by the C++ TextColumn
//     formatter, so the filename is stored in the task description;
//   - SIGINT / Ctrl+C sets the shared cancel flag (workers stop mid-copy),
//     like Python's done_event on SIGINT.
#include <rich_core.h>
#include <atomic>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <progress/Progress.h>
#include "example_util.h"
#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

static rich::Console console;
static rich::progress::Progress progress(
    std::vector<rich::progress::Progress::AnyColumn>{
        rich::progress::Progress::AnyColumn::of(std::make_shared<
            rich::progress::TextColumn>("[bold blue]{task.description}", "none",
                                       "right")),
        rich::progress::Progress::AnyColumn::of(
            std::make_shared<rich::progress::BarColumn>(
                rich::progress::BarColumn())),
        rich::progress::Progress::AnyColumn::of(
            std::make_shared<rich::progress::TextColumn>(
                "[progress.percentage]{task.percentage:>3.1f}%")),
        rich::progress::Progress::AnyColumn::of_text("\xe2\x80\xa2"),  // •
        rich::progress::Progress::AnyColumn::of(std::make_shared<
            rich::progress::DownloadColumn>(
                rich::progress::DownloadColumn())),
        rich::progress::Progress::AnyColumn::of_text("\xe2\x80\xa2"),
        rich::progress::Progress::AnyColumn::of(std::make_shared<
            rich::progress::TransferSpeedColumn>(
                rich::progress::TransferSpeedColumn())),
        rich::progress::Progress::AnyColumn::of_text("\xe2\x80\xa2"),
        rich::progress::Progress::AnyColumn::of(std::make_shared<
            rich::progress::TimeRemainingColumn>(
                rich::progress::TimeRemainingColumn()))});

static std::atomic<bool> cancel{false};
static std::mutex queue_mutex;
struct Job {
    rich::progress::TaskId id;
    std::string url;
    std::string path;
};
static std::vector<Job> jobs;
static size_t next_job = 0;

static void copy_url(rich::progress::TaskId task_id, const std::string& url,
                     const std::string& path) {
    console.log({std::string("Requesting ") + url});
    std::ifstream response(url, std::ios::binary);
    if (!response) {
        console.log({std::string("failed to open ") + url});
        return;
    }
    response.seekg(0, std::ios::end);
    const double total = static_cast<double>(response.tellg());
    response.seekg(0, std::ios::beg);
    // Python: progress.update(task_id, total=int(...)) — no Content-Length
    // equivalent for local files, the size comes from the filesystem.
    rich::progress::Progress::Update u;
    u.total = total;
    progress.update(task_id, u, progress.now());
    std::ofstream dest_file(path, std::ios::binary);
    progress.start_task(task_id, progress.now());
    for (;;) {
        char buffer[32768];
        response.read(buffer, sizeof buffer);
        const auto n = response.gcount();
        if (n <= 0) break;
        dest_file.write(buffer, static_cast<std::streamsize>(n));
        progress.advance(task_id, static_cast<double>(n), progress.now());
        if (cancel.load()) return;
    }
    console.log({std::string("Downloaded ") + path});
}

static void download(const std::vector<std::string>& urls,
                     const std::string& dest_dir) {
    progress.start();
    for (const auto& url : urls) {
        std::string filename = url;
        const auto slash = url.find_last_of("/\\");
        if (slash != std::string::npos) filename = url.substr(slash + 1);
        const std::string dest_path = dest_dir + "/" + filename;
        // Python: add_task("download", filename=filename, start=False) —
        // the filename column comes from fields; here it is the description.
        const auto task_id =
            progress.add_task(filename, std::nullopt, 0.0, true, false,
                              progress.now());
        jobs.push_back({task_id, url, dest_path});
    }
    std::vector<std::jthread> pool;
    for (int worker = 0; worker < 4; ++worker) {
        pool.emplace_back([&] {
            // The whole queue is populated before the workers start, so no
            // condition variable is needed: take the next job, or stop when
            // the queue is drained.
            for (;;) {
                Job job;
                {
                    std::unique_lock lk(queue_mutex);
                    if (cancel.load() || next_job >= jobs.size()) return;
                    job = jobs[next_job++];
                }
                copy_url(job.id, job.url, job.path);
            }
        });
    }
    for (auto& worker : pool) worker.join();  // Python: pool.__exit__
    progress.stop();
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleCtrlHandler([](DWORD) { cancel = true; return TRUE; }, TRUE);
#else
    std::signal(SIGINT, [](int) { cancel = true; });
#endif
    progress.set_console(&console);
    progress.set_get_time(rich_examples::steady_s);
    std::vector<std::string> urls(argv + 1, argv + argc);
    if (!urls.empty()) {
        download(urls, ".");
    } else {
        std::cout << "Usage:\n\t" << argv[0] << " FILE1 FILE2 FILE3 (etc)"
                  << std::endl;
    }
    return 0;
}
