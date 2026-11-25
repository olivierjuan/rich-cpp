// Counterpart of rich/examples/attrs.py
// Divergence: no Python `attrs` library in C++; the classes are modeled by
// hand and the Pretty tree is built with rich::pretty::Node (the generic
// pretty<T> only covers scalar/vector/map/pair/tuple types). The "without
// Rich" column is the compact repr, which Node::iter_tokens reproduces.
#include <rich_core.h>
#include <Pretty.h>
#include <panel/Table.h>
#include <string>
#include <vector>

using rich::pretty::Node;

static Node field(std::string value_repr) {
    Node n;
    n.value_repr = std::move(value_repr);
    return n;
}

// Object field: nested value with a Python `name=` prefix (key folded into
// the open brace so the separator is "=" instead of ": ").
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

static Node obj(const std::string& cls, std::vector<Node> fields,
                std::string empty_repr) {
    Node n;
    n.open_brace = cls + "(";
    n.close_brace = ")";
    n.empty = std::move(empty_repr);
    n.children = std::move(fields);
    return n;
}

static Node list_of(std::vector<Node> items) {
    Node n;
    n.open_brace = "[";
    n.close_brace = "]";
    n.empty = "[]";
    n.children = std::move(items);
    return n;
}

int main() {
    rich::Console console;

    // Point3D(x=20, y=50), z default 0
    Node p1 = obj("Point3D", {field("x=20"), field("y=50"), field("z=0")},
                  "Point3D()");
    Node p2 = obj("Point3D", {field("x=50"), field("y=15"), field("z=-45.34")},
                  "Point3D()");
    Node p3 = obj("Point3D", {field("x=3.1426"), field("y=83.2323"), field("z=-16")},
                  "Point3D()");
    Node tri = obj("Triangle",
                   {obj_field("point1", p1), obj_field("point2", p2),
                    obj_field("point3", p3)},
                   "Triangle()");
    Node model =
        obj("Model",
            {field("name='Alien#1'"),
             obj_field("triangles", list_of({std::move(tri)}))},
            "Model()");

    std::string plain;
    model.iter_tokens(plain);  // Python attrs repr(model)

    rich::table::Table t("attrs *with* Rich");
    t.add_column("attrs *without* Rich");
    t.add_row({rich::pretty::render(model, 80), plain});
    console.print(rich::AnyRenderable(std::move(t)));
    return 0;
}
