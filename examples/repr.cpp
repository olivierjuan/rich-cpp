// Counterpart of rich/examples/repr.py
// Divergence: no rich.repr decorator in C++; the pretty tree for the Bird
// objects is built by hand with rich::pretty::Node. Python's
// @rich.repr.auto repr shows every field, so every field is rendered here.
#include <rich_core.h>
#include <string>
#include <vector>
#include <Pretty.h>

using rich::pretty::Node;

static Node field(std::string value_repr) {
    Node n;
    n.value_repr = std::move(value_repr);
    return n;
}

static Node str(std::string s) {
    return field("'" + s + "'");
}

static Node obj_field(const std::string& name, Node value) {
    if (value.value_repr.empty() && !value.children.empty())
        value.open_brace = name + "=" + value.open_brace;
    else {
        Node n;
        n.value_repr = name + "=" + value.value_repr;
        return n;
    }
    return value;
}

static Node list_of(std::vector<Node> items) {
    Node n;
    n.open_brace = "[";
    n.close_brace = "]";
    n.empty = "[]";
    n.children = std::move(items);
    return n;
}

static Node bird(const std::string& name, std::vector<std::string> eats,
                 bool fly, bool extinct) {
    std::vector<Node> fields;
    fields.push_back(field("name='" + name + "'"));
    std::vector<Node> eats_items;
    for (auto& e : eats) eats_items.push_back(str(e));
    fields.push_back(obj_field("eats", list_of(std::move(eats_items))));
    fields.push_back(field(std::string("fly=") + (fly ? "True" : "False")));
    fields.push_back(
        field(std::string("extinct=") + (extinct ? "True" : "False")));
    Node n;
    n.open_brace = "Bird(";
    n.close_brace = ")";
    n.empty = "Bird()";
    n.children = std::move(fields);
    return n;
}

int main() {
    rich::Console console;

    Node gull = bird("gull", {"fish", "chips", "ice cream", "sausage rolls"}, true, false);
    Node penguin = bird("penguin", {"fish"}, false, false);
    Node dodo = bird("dodo", {"fruit"}, false, true);

    Node birds;  // dict
    birds.open_brace = "{";
    birds.close_brace = "}";
    birds.empty = "{}";
    for (auto* b : {&gull, &penguin, &dodo})
        birds.children.push_back(*b);
    birds.children[0].key_repr = "'gull'";
    birds.children[1].key_repr = "'penguin'";
    birds.children[2].key_repr = "'dodo'";

    console.print(rich::pretty::render(birds, 80));
    return 0;
}
