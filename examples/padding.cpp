// Counterpart of rich/examples/padding.py
// Padding("Hello", (2, 4), style="on blue", expand=False) — pad (2, 4) is
// top/bottom 2, left/right 4; expand=False is emulated by Constrain at the
// measured content width.
#include <rich_core.h>
#include <panel/Constrain.h>
#include <panel/Padding.h>

int main() {
    rich::Console console;
    rich::AnyRenderable inner(rich::StyledText{"Hello"});
    auto lr = rich::AnyRenderable(
        rich::decorator::Padding(inner, /*pad_tb=*/0, /*pad_lr=*/4, "on blue"));
    auto tb = rich::AnyRenderable(
        rich::decorator::Padding(lr, /*pad_tb=*/2, /*pad_lr=*/4, "on blue"));
    const auto m = tb.measure(console, rich::Options{});
    console.print(rich::AnyRenderable(
        rich::constrain::Constrain(std::move(tb), m.second)));
    return 0;
}
