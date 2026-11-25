// Counterpart of rich/examples/group.py
#include <rich_core.h>
#include <panel/Panel.h>

int main() {
    rich::Console console;
    using rich::panel::PanelOptions;
    rich::AnyRenderable hello =
        rich::panel::panel(PanelOptions{.style = "on blue"})(
            rich::AnyRenderable(rich::StyledText{"Hello"}));
    rich::AnyRenderable world =
        rich::panel::panel(PanelOptions{.style = "on red"})(
            rich::AnyRenderable(rich::StyledText{"World"}));
    rich::Group group{{hello, world}};
    console.print(rich::AnyRenderable(
        rich::panel::Panel(std::move(group), PanelOptions{})));
    return 0;
}
