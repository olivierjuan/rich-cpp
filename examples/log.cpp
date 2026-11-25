// Counterpart of rich/examples/log.py — a simulation of Rich console
// logging.
// Divergences:
//   - Console(theme=...) has no C++ option; the theme is installed with
//     use_theme (RAII scope);
//   - log_locals=True captures Python caller locals; here the locals are
//     given explicitly via LogOptions.locals (ScopeRenderable).
#include <rich_core.h>
#include <scope/Scope.h>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <Pretty.h>
#include <Highlighter.h>
#include "example_util.h"

using rich::pretty::Node;

static Node str_field(const std::string& key, const std::string& value) {
    Node n;
    n.key_repr = "'" + key + "'";
    n.value_repr = "'" + value + "'";
    return n;
}

static Node int_list(const std::string& key, std::vector<int> values) {
    Node n;
    n.key_repr = "'" + key + "'";
    n.open_brace = "[";
    n.close_brace = "]";
    for (int v : values) {
        Node it;
        it.value_repr = std::to_string(v);
        n.children.push_back(it);
    }
    return n;
}

int main(int argc, char** argv) {
    const auto args = rich_examples::parse(argc, argv);
    rich::Console console;

    // RequestHighlighter(RegexHighlighter): base_style "req.", patterns as
    // in the Python example (named groups map to the theme prefix).
    rich::RegexHighlighter request_highlighter(
        {"^(?P<protocol>\\w+) (?P<method>\\w+) (?P<path>\\S+) (?P<result>\\w+) "
         "(?P<stats>\\[.+\\])$",
         "\\/(?P<filename>\\w+\\..{3,4})"},
        "req.");

    const std::map<std::string, std::string> theme_defs = {
        {"req.protocol", "dim bold green"},
        {"req.method", "bold cyan"},
        {"req.path", "magenta"},
        {"req.filename", "bright_magenta"},
        {"req.result", "yellow"},
        {"req.stats", "dim"}};
    rich::Theme theme(theme_defs);
    auto theme_scope = console.use_theme(theme);

    console.log({"Server starting..."});
    console.log({"Serving on http://127.0.0.1:8000"});

    rich_examples::sleep_s(1, args);

    console.log(rich::AnyRenderable(
        request_highlighter("HTTP GET /foo/bar/baz/egg.html 200 "
                            "[0.57, 127.0.0.1:59076]")));
    console.log(rich::AnyRenderable(
        request_highlighter("HTTP GET /foo/bar/baz/background.jpg 200 "
                            "[0.57, 127.0.0.1:59076]")));

    rich_examples::sleep_s(1, args);

    // test_locals: log the batch message with explicit locals.
    std::vector<Node> batch;
    {
        Node d;
        d.open_brace = "{";
        d.close_brace = "}";
        d.empty = "{}";
        d.children.push_back(str_field("jsonrpc", "2.0"));
        d.children.push_back(str_field("method", "sum"));
        d.children.push_back(int_list("params", {1, 2, 4}));
        d.children.push_back(str_field("id", "1"));
        batch.push_back(d);

        d = Node{};
        d.open_brace = "{";
        d.close_brace = "}";
        d.children.push_back(str_field("jsonrpc", "2.0"));
        d.children.push_back(str_field("method", "notify_hello"));
        d.children.push_back(int_list("params", {7}));
        batch.push_back(d);

        d = Node{};
        d.open_brace = "{";
        d.close_brace = "}";
        d.children.push_back(str_field("jsonrpc", "2.0"));
        d.children.push_back(str_field("method", "subtract"));
        d.children.push_back(int_list("params", {42, 23}));
        d.children.push_back(str_field("id", "2"));
        batch.push_back(d);

        d = Node{};
        d.open_brace = "{";
        d.close_brace = "}";
        d.children.push_back(str_field("foo", "boo"));
        batch.push_back(d);

        d = Node{};
        d.open_brace = "{";
        d.close_brace = "}";
        d.children.push_back(str_field("jsonrpc", "2.0"));
        d.children.push_back(str_field("method", "foo.get"));
        Node params;
        params.key_repr = "'params'";
        params.open_brace = "{";
        params.close_brace = "}";
        params.children.push_back(str_field("name", "myself"));
        {
            Node en;
            en.key_repr = "'enable'";
            en.value_repr = "False";
            params.children.push_back(en);
        }
        {
            Node gr;
            gr.key_repr = "'grommits'";
            gr.value_repr = "None";
            params.children.push_back(gr);
        }
        d.children.push_back(params);
        d.children.push_back(str_field("id", "5"));
        batch.push_back(d);

        d = Node{};
        d.open_brace = "{";
        d.close_brace = "}";
        d.children.push_back(str_field("jsonrpc", "2.0"));
        d.children.push_back(str_field("method", "get_data"));
        d.children.push_back(str_field("id", "9"));
        batch.push_back(d);
    }

    std::vector<std::string> objects;
    objects.push_back("[b]JSON[/b] RPC [i]batch[/i]");
    for (const auto& dict : batch) {
        std::string s;
        dict.iter_tokens(s);
        objects.push_back(s);
    }

    std::string joined;
    for (size_t i = 0; i < objects.size(); ++i) {
        if (i) joined += " ";
        joined += objects[i];
    }

    rich::LogOptions opts;
    rich::ScopeRenderable locals;
    locals.title = "[i]locals";
    locals.items.push_back(
        {"foo", rich::pretty::pretty(std::make_tuple(1, 2, 3))});
    locals.items.push_back({"movies", rich::pretty::pretty(
        std::vector<std::string>{"Deadpool", "Rise of the Skywalker"})});
    opts.locals = rich::AnyRenderable(std::move(locals));
    console.log({joined}, opts);
    return 0;
}
