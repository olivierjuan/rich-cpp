// Counterpart of rich/examples/rainbow.py
#include <rich_core.h>
#include <cstdlib>
#include <Text.h>
#include <Highlighter.h>

struct RainbowHighlighter : rich::Highlighter {
    void highlight(rich::text::Text& text) const override {
        for (size_t i = 0; i < text.cell_len(); ++i) {
            rich::Style s;
            s.color = rich::Color::charcoal(static_cast<uint8_t>(16 + rand() % 240));
            text.stylize(s, static_cast<long long>(i), static_cast<long long>(i) + 1);
        }
    }
};

int main() {
    rich::Console console;
    const char* sentence = "I must not fear. Fear is the mind-killer.";
    RainbowHighlighter highlighter;
    auto text = highlighter(sentence);
    console.print(rich::AnyRenderable(std::move(text)));
    return 0;
}
