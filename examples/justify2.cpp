// Counterpart of rich/examples/justify2.py
#include <rich_core.h>
#include <panel/Align.h>
#include <panel/Panel.h>

int main() {
    rich::Console console(std::cout, rich::ConsoleOptions{.width = 20});
    console.print("rich");
    for (rich::align::Justify j :
         {rich::align::Justify::Left, rich::align::Justify::Center,
          rich::align::Justify::Right}) {
        auto panel = rich::AnyRenderable(rich::panel::Panel(
            rich::AnyRenderable(rich::StyledText{"rich"}),
            rich::panel::PanelOptions{.expand = false, .style = "on red"}));
        console.print(rich::AnyRenderable(
            rich::align::Align(std::move(panel), j)));
    }
    return 0;
}
