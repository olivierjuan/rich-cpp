#pragma once
// Small argv helpers shared by the rich-cpp examples (counterparts of the
// Python rich/examples scripts). The Python originals run at a fixed pace
// (or forever); these options let an animated example be verified quickly
// without changing its default behavior:
//   --scale <factor>   multiply every sleep (default 1.0)
//   --max <seconds>    stop infinite loops after this many seconds (0 = never)
#include <chrono>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>

namespace rich_examples {

struct DemoArgs {
  double scale{1.0};
  std::chrono::milliseconds max{0}; // 0 = unlimited
};

inline DemoArgs parse(int argc, char **argv) {
  DemoArgs a;
  for (int i = 1; i < argc; ++i) {
    std::string s = argv[i];
    if (s == "--scale" && i + 1 < argc)
      a.scale = std::atof(argv[++i]);
    else if (s == "--max" && i + 1 < argc)
      a.max = std::chrono::milliseconds(std::atoi(argv[++i]) * 1000);
  }
  if (a.scale <= 0.0)
    a.scale = 1.0;
  return a;
}

inline void sleep_s(double seconds, const DemoArgs &a) {
  const auto ms = std::chrono::milliseconds(
      static_cast<long long>(seconds * a.scale * 1000.0));
  // Spin on the steady clock instead of std::this_thread::sleep_for: on
  // this Windows VM the OS sleep call intermittently never wakes the
  // thread (observed: Sleep(1)/sleep_for(1ms) loops hang after a few
  // hundred iterations with the thread blocked at 0 CPU). The steady
  // clock keeps advancing, so a busy-wait is deterministic here.
  if (ms.count() <= 0)
    return;
  const auto end = std::chrono::steady_clock::now() + ms;
  while (std::chrono::steady_clock::now() < end) {
  }
}

// Monotonic clock in seconds (Python's default Progress
// get_time=time.monotonic).
inline double steady_s() {
  return std::chrono::duration<double>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

// AnyRenderable copies the wrapped object; Live examples need the display to
// see in-place mutations (Python's Live re-renders the same object each
// refresh). LiveRef wraps a shared object by reference.
template <typename T> struct LiveRef {
  std::shared_ptr<T> obj;
};

template <typename T>
std::vector<rich::Segment> render_item(const LiveRef<T> &r,
                                       const rich::Console &con,
                                       const rich::Options &opt) {
  return render_item(*r.obj, con, opt);
}

template <typename T>
std::pair<size_t, size_t> measure_item(const LiveRef<T> &r,
                                       const rich::Console &con,
                                       const rich::Options &opt) {
  return measure_item(*r.obj, con, opt);
}

} // namespace rich_examples
