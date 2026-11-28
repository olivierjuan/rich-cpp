# rich::prompt — core/prompt.h

- `Prompt::ask(Console&, std::string_view, Options = {})` → `std::string`; numeric overloads return `long long` / `double` (Python's `IntPrompt`/`FloatPrompt`).
- `Confirm::ask(Console&, std::string_view, Options = {}, std::optional<bool> def = nullopt)` → `bool`; choices default to `y`/`n`.
- `Options { choices, show_default, password, ... }`.
- Errors: `PromptError`, `InvalidResponse` (thrown for rejected input; the ask loop re-prompts).
- `Console::input(prompt, markup = true, password = false, bool *eof = nullptr)` — the low-level one-liner.
