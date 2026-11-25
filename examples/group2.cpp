// Counterpart of rich/examples/group2.py — the @group() decorator as a
// function returning a rich::Group.
#include <rich_core.h>
#include <panel/Panel.h>

rich::Group get_panels() {
    using rich::panel::PanelOptions;
    rich::AnyRenderable hello =
        rich::panel::panel(PanelOptions{.style = "on blue"})(
            rich::AnyRenderable(rich::StyledText{"Hello"}));
    rich::AnyRenderable world =
        rich::panel::panel(PanelOptions{.style = "on red"})(
            rich::AnyRenderable(rich::StyledText{"World"}));
    return rich::Group{std::vector<rich::AnyRenderable>{hello, world}};
}

int main() {
    rich::Console console;
    console.print(rich::AnyRenderable(
        rich::panel::Panel(get_panels(), rich::panel::PanelOptions{})));
    return 0;
}
