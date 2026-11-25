// Counterpart of rich/examples/screen.py — demonstration of Console.screen()
#include <rich_core.h>
#include <panel/Align.h>
#include <panel/Panel.h>
#include "example_util.h"

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    auto screen = console.screen(true, "bold white on red");
    // Align.center("[blink]Don't Panic![/blink]", vertical="middle")
    auto text = rich::AnyRenderable(rich::align::Align(
        rich::AnyRenderable(rich::StyledText{"[blink]Don't Panic![/blink]"}),
        rich::align::Justify::Center, "", rich::align::VAlign::Middle));
    screen.update({rich::AnyRenderable(
                       rich::panel::Panel(std::move(text),
                                          rich::panel::PanelOptions{}))});
    rich_examples::sleep_s(5, args);
    return 0;
}
