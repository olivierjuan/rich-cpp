# rich::json_view — json/json.h

- `json(std::string_view json_str)` → `AnyRenderable` — colored JSON tree renderable:

```cpp
console.print(rich::json_view::json(R"({"a": 1, "b": [2, 3]})"));
```

- `console.print_json(json_str)` — the same renderable from the console.

The parser is a recursive-descent JSON reader; nested objects/arrays render as a [tree](../tree.md) with styled keys and values.
