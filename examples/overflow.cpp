// Counterpart of rich/examples/overflow.py
#include <rich_core.h>
#include <Text.h>

int main() {
    rich::Console console(std::cout, rich::ConsoleOptions{.width = 14});
    const char* supercali = "supercalifragilisticexpialidocious";
    struct { const char* name; rich::Overflow ov; } modes[] = {
        {"fold", rich::Overflow::Fold},
        {"crop", rich::Overflow::Crop},
        {"ellipsis", rich::Overflow::Ellipsis},
    };
    for (const auto& m : modes) {
        console.rule(m.name);
        rich::text::Text t(supercali, rich::parse_style_def("bold blue"));
        t.set_overflow(m.ov);
        console.print(rich::AnyRenderable(std::move(t)));
        console.line();
    }
    return 0;
}
