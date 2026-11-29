# rich::inspect — inspect/inspect.h

- `struct Field { name, value, is_callable{false}, error, signature, doc }` — one row.
- `class Inspect` — the object-summary panel: `title`, `signature`, `prefix{"def"}`, `qualname`, `doc`, `value_repr`, `fields`, `not_shown_count`, plus flags `docs{true}`, `methods{false}`, `value{true}`, `sort{true}`.
- Print with `console.print(rich::AnyRenderable(ins))`.

![Inspect](../imgs/inspect.png)
