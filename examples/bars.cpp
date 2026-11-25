// Counterpart of rich/examples/bars.py — render a sort-of circle with Bar.
#include <rich_core.h>
#include <Bar.h>
#include <cmath>
#include <cstdint>
#include <panel/Align.h>

int main() {
    rich::Console console;
    const int SIZE = 40;
    for (int row = 0; row < SIZE; ++row) {
        const double y = (row / (SIZE - 1)) * 2 - 1;
        const double x = std::sqrt(1 - y * y);
        const auto color =
            rich::Color::rgb(static_cast<uint8_t>((1 + y) * 127.5), 0, 0);
        rich::Bar bar(2, 1 - x, 1 + x, SIZE * 2);
        bar.style.color = color;
        console.print(rich::AnyRenderable(
            rich::align::Align(rich::AnyRenderable(bar),
                               rich::align::Justify::Center)));
    }
    return 0;
}
