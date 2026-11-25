// Counterpart of rich/examples/justify.py
#include <rich_core.h>
#include <panel/Align.h>

int main() {
    rich::Console console(std::cout, rich::ConsoleOptions{.width = 20});
    console.print("rich");
    for (rich::align::Justify j :
         {rich::align::Justify::Left, rich::align::Justify::Center,
          rich::align::Justify::Right}) {
        auto text = rich::AnyRenderable(rich::StyledText{"rich"});
        console.print(rich::AnyRenderable(
            rich::align::Align(std::move(text), j, "bold white on blue")));
    }
    return 0;
}
