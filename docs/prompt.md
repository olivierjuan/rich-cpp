# Prompts

Rich provides helpers to ask the user for input, with default handling and validation. The simplest is `Console::input`, which prints the prompt (as [markup](markup.md), without a trailing newline) and reads one line:

```cpp
std::string name = console.input("What is your [i]name[/i]? ");
std::string secret = console.input("Password: ", /*markup=*/true, /*password=*/true);
```

## Prompt

`rich::prompt::Prompt::ask` adds default display, choice validation and retries on invalid responses:

```cpp
#include <prompt.h>

std::string continuation = rich::prompt::Prompt::ask(
    console, "Continue?", rich::prompt::Options{.choices = {"y", "n"}});
```

`Options` include:

- `choices` — the accepted responses (empty = anything).
- `show_default` — render `(<default>)` after the prompt.
- `password` — suppress echo.

Invalid input raises `rich::prompt::InvalidResponse` (a `PromptError`); the ask loop re-prompts until the response is valid, as Python's prompt does.

Numeric prompts mirror Python's `IntPrompt`/`FloatPrompt` with the same `ask` shape, returning `long long` / `double`.

## Confirm

`rich::prompt::Confirm::ask` asks a yes/no question and returns a bool:

```cpp
bool ok = rich::prompt::Confirm::ask(console, "Delete files?", {}, true);
```

The third argument is an `Options` override; the fourth is the default (`true` = yes, `nullopt` = no default). Confirm defaults its choices to `y`/`n`.
