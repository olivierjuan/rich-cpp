#pragma once
// Port of the rich top-level convenience API (rich/__init__.py): a
// lazily-created global console plus module-level print / print_json /
// reconfigure. Python's global console is Console() (width=None ->
// auto-detect); C++ width=0 is the auto-detect marker. The stream is fixed
// to stdout — the only stream Python's global console can have.
#include <rich_core.h>
#include <string>
#include <string_view>

namespace rich {

// Python rich.get_console: lazily-created global Console (stdout).
inline Console& get_console() {
    static Console con(std::cout, ConsoleOptions{.width = 0});
    return con;
}

// Python rich.reconfigure(*args, **kwargs): replace the global console with
// a freshly constructed Console; existing references keep seeing the new
// state. C++ mirror: swap the global console's options in place.
inline void reconfigure(ConsoleOptions options) {
    get_console().reconfigure(std::move(options));
}

// Python rich.print(*objects, sep=" ", end="\n"): join the objects with the
// separator and print on the global console (C++: default separator " ",
// like Python; the default end "\n" is what Console::print emits).
template<class... Args>
inline void print(Args... args) {
    std::string joined;
    for (const auto& a : {args...}) {
        if (!joined.empty()) joined += " ";
        joined += std::string(a);
    }
    get_console().print(joined);
}

// Python rich.print_json: pretty-print JSON on the global console.
inline void print_json(std::string_view json_str) {
    get_console().print_json(json_str);
}

} // namespace rich
