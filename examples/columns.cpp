// Counterpart of rich/examples/columns.py — display content in columns.
// Divergence: no network; the 30 users are deterministic synthetic data
// (same shape as the randomuser.me payload: name first/last + location
// country) instead of an HTTP fetch. The raw-data print shows a compact
// JSON array (Python prints the expanded list of dicts via pretty).
#include <rich_core.h>
#include <panel/Columns.h>
#include <panel/Panel.h>
#include <string>
#include <vector>
#include <Text.h>
#include <panel/Padding.h>

static const char* const first_names[] = {"Aiden", "Bella", "Carlos", "Dana",
                                          "Ethan", "Fiona", "Gabriel", "Hana",
                                          "Ivan", "Julia", "Kofi", "Lena",
                                          "Marco", "Nina", "Omar", "Priya",
                                          "Quinn", "Rosa", "Stefan", "Tara",
                                          "Umut", "Vera", "Wade", "Ximena",
                                          "Yusuf", "Zoe", "Andre", "Carmen",
                                          "Diego", "Elif"};
static const char* const last_names[] = {"Smith", "Johnson", "Garcia", "Brown",
                                         "Martin", "Thompson", "Robert", "Lewis",
                                         "Clark", "Lee", "Walker", "Hall",
                                         "Allen", "Young", "King", "Wright",
                                         "Scott", "Green", "Adams", "Baker",
                                         "Nelson", "Hill", "Ramirez", "Campbell",
                                         "Mitchell", "Roberts", "Carter",
                                         "Phillips", "Evans", "Turner"};
static const char* const countries[] = {"United States", "Brazil", "India",
                                        "United Kingdom", "Germany", "France",
                                        "Japan", "Canada", "Australia", "Mexico",
                                        "Spain", "Italy", "Netherlands", "Sweden",
                                        "Norway", "Poland", "Greece", "Portugal",
                                        "Belgium", "Austria", "Ireland",
                                        "Denmark", "Finland", "Chile",
                                        "Argentina", "New Zealand",
                                        "South Africa", "Singapore", "Iceland",
                                        "Estonia"};

struct User {
    std::string first;
    std::string last;
    std::string country;
};

static std::string get_content(const User& user) {
    // f"[b]{name}[/b]\n[yellow]{country}"
    return "[b]" + user.first + " " + user.last + "[/b]\n[yellow]" +
           user.country;
}

int main() {
    rich::Console console;

    std::vector<User> users;
    for (int i = 0; i < 30; ++i)
        users.push_back({first_names[i], last_names[i], countries[i]});

    // Raw data (compact JSON, as a single line of Text).
    std::string json = "[";
    for (size_t i = 0; i < users.size(); ++i) {
        if (i) json += ", ";
        json += "{\"name\": {\"first\": \"" + users[i].first +
                "\", \"last\": \"" + users[i].last +
                "\"}, \"location\": {\"country\": \"" + users[i].country +
                "\"}}";
    }
    json += "]";
    console.print(rich::AnyRenderable(rich::text::Text(json)));

    std::vector<rich::AnyRenderable> user_renderables;
    for (const auto& user : users)
        user_renderables.push_back(rich::AnyRenderable(rich::panel::Panel(
            rich::AnyRenderable(rich::StyledText{get_content(user)}),
            rich::panel::PanelOptions{.expand = true})));

    rich::decorator::Columns columns(
        user_renderables, rich::decorator::Columns::Options{});
    console.print(rich::AnyRenderable(std::move(columns)));
    return 0;
}
