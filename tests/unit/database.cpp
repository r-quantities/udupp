#include "check.hpp"

#include <map>
#include <string>
#include <utility>

using namespace test;

namespace {

const std::string head = "format: 1\nunits:\n";

/// "ok", or the message of the error.
std::string load(const std::string& text) {
    auto r = udu::System::empty().try_load(text, "test");
    return r ? "ok" : r.error().message;
}

}  // namespace

TEST("YAML") {
    CHECK_EQ(load(head + "  - names: [meter, metre]  # comment\n    symbols: "
                         "'m'\n    base: length\n"),
             "ok");
    CHECK_EQ(load(head + "  - symbols: \"m\"\r\n    base: length\r\n"), "ok");
}

TEST("YAML with values in several lines") {
    // Each break is a space
    udu::System folded = udu::System::empty();
    CHECK_EQ(outcome(folded.try_load(
                 head + "  - names: [meter,\n      metre]  # end\n"
                        "    description: one\n      'two'\r\n"
                        "        - three: four # five\n    base: length\n"
                        "  - names: b\n    def: 2\n      m\n",
                 "test")),
             "invalid_database");  // ": " needs quotes in any line
    CHECK_EQ(outcome(folded.try_load(
                 head + "  - names: [meter,\n      metre]  # end\n"
                        "    description: one\n      'two'\r\n"
                        "        - three # four\n    base: length\n"
                        "  - names: b\n    def: '2\n      metre'\n",
                 "test")),
             "ok");
    CHECK_EQ(folded.lookup("metre").entry->definition.description,
             "one 'two' - three");
    CHECK_EQ(folded.lookup("b").entry->definition.def, "2 metre");
}

TEST("Categories in YAML") {
    udu::System sys = udu::System::empty();
    CHECK_EQ(
        outcome(sys.try_load(head + "  metric:  # comment\n"
                                    "  - names: meter\n    base: length\n"
                                    "  - names: click\n    def: 1000 meter\n"
                                    "\n  imperial:\n"
                                    "  - names: foot|feet\n"
                                    "    def: 0.3048 meter\n",
                             "test")),
        "ok");
    auto category = [&](const char* name) {
        return sys.lookup(name).entry->definition.category;
    };
    CHECK_EQ(category("meter"), "metric");
    CHECK_EQ(category("click"), "metric");
    CHECK_EQ(category("feet"), "imperial");
    CHECK_EQ(outcome(sys.try_load(head + "  - names: b\n    def: 2\n", "test")),
             "ok");
    CHECK_EQ(category("b"), "");
}

TEST("Errors in YAML") {
    const std::pair<const char*, const char*> bad[] = {
        {"  - names: a\n    names: b\n", "test:4: duplicate key 'names'"},
        {"  - names: a\n    nmae: b\n", "test:3: unknown key 'nmae' in a unit"},
        {"  - names: [a, b\n", "test:3: the list is not closed"},
        {"  - names: 'a\n", "test:3: unterminated quote"},
        {"  - names: [a,\n      b\n    base: x\n",
         "test:3: the list is not closed"},
        {"  - names: 'a'# b\n", "test:3: unexpected text after the value"},
        {"  - names: a # b\n      c\n",
         "test:3: a value cannot go on after a comment"},
        {"  - names: a\n\n      c\n    base: x\n",
         "test:5: expected 'key: value'"},
        {"  - names: a\n      b\n    base: x\n    nmae: b\n",
         "test:3: unknown key 'nmae' in a unit"},
        {"  - names: a\n      c\n    def: b # c\n    def: b\n",
         "test:6: duplicate key 'def'"},
        {"  - names: a\n    \tb\n", "test:4: tabs are not allowed"},
        {"\t- names: a\n", "test:3: tabs are not allowed"},
        {"   - names: a\n", "test:3: bad indentation"},
        {"    names: a\n", "test:3: bad indentation"},
        {"  - names: %\n", "test:3: a value cannot start with '%': use quotes"},
        {"  - names: &a b\n",
         "test:3: a value cannot start with '&': use quotes"},
        {"  - names: a: b\n", "test:3: ': ' inside a value: use quotes"},
        {"  - names:\n", "test:3: missing value"},
        {"  - names: [a] b\n", "test:3: unexpected text after the list"},
        {"  - names: [[a]]\n",
         "test:3: a value cannot start with '[': use quotes"},
        {"  - names: a\n    override: true\n",
         "test:3: 'override' must be 'yes' or 'no'"},
        {"  - names: a\n    def: |\n",
         "test:4: a value cannot start with '|': use quotes"},
        {"units:\n", "test:3: duplicate key 'units'"},
        {"  a:\n  - names: b\n    base: c\n  a:\n",
         "test:6: duplicate key 'a'"},
        {"  - names: b\n    base: c\n  a:\n",
         "test:5: all the units must be in a category, or none"},
        {"  a: b\n", "test:3: bad indentation"},
        {" a:\n", "test:3: missing value"},
        {"---\n", "test:3: expected 'key: value'"},
        {"  - names: a\n",
         "test: The unit 'a' needs either a definition or a dimension."},
        {"  - names: a\xff\n", "test:3: invalid UTF-8"}};
    for (auto [text, message] : bad)
        CHECK_EQ(load(head + text), message);
    CHECK_EQ(load("units:\n"), "test:2: missing 'format: 1'");
}

// It is made before main(), and before the variables of the library if they are
// not constants.
const udu::System before_main;

TEST("A global system") {
    CHECK_EQ(before_main.parse("km").base().str(), "m");
}

TEST("XML") {
    CHECK_EQ(load("<unit-system><unit><base/><name><singular>x</singular></"
                  "name></unit>\n<unit><def>2 "
                  "x</def><symbol>&#x3b1;</symbol></unit></unit-system>"),
             "ok");
    CHECK_EQ(load("<unit-system>\n<unit>\n</unit-system>"),
             "test:3: expected '</unit>'");
    CHECK_EQ(load("<unit-system>\n<unit><base/></unit></unit-system>"),
             "test:2: a unit needs a name or a symbol");
    CHECK_EQ(load("<unit-system><unit><base/><aliases><symbol>x</symbol>"
                  "</aliases></unit></unit-system>"),
             "ok");
    CHECK_EQ(load("<unit-system>&nope;</unit-system>"),
             "test:1: unknown entity 'nope'");
    for (const char* cut : {"<u", "<u a", "<u a=", "<u a='", "<u>", "<u>&",
                            "<u><", "<u></", "<u></u", "<!--", "<"})
        CHECK(load(cut) != "ok");
    CHECK_EQ(load("<!DOCTYPE a><unit-system/>"),
             "test:1: not supported in XML databases: '<!DOCTYPE'");
}

TEST("The units of the built-in database have a category") {
    const udu::System sys;
    std::map<std::string, int> count;
    for (const udu::Entry& e : sys.entries())
        ++count[e.definition.category];
    CHECK_EQ(count.size(), std::size_t{4});
    CHECK_EQ(count["base"], 7);
    CHECK_EQ(count["derived"], 23);
    CHECK(count["accepted"] > 0);
    CHECK(count["common"] > 0);
    CHECK_EQ(sys.lookup("hour").entry->definition.category, "accepted");
}

TEST("The units of the built-in database agree with each other") {
    auto same = [](const char* a, const char* b) {
        check(u(a) == u(b), __FILE__, __LINE__, std::string(a) + " is " + b);
    };
    same("16 avoirdupois_ounce", "pound");
    same("7000 grain", "pound");
    same("24 sidereal_hour", "sidereal_day");
    same("eV", "e V");
    same("Da", "u");
    same("acre", "43560 ft^2");
    same("acre_foot", "acre foot");
    same("lbf", "4.4482216152605 N");
    same("statvolt statampere", "1e-7 W");
    same("nmi", "1852 m");
    same("Qm", "1e30 m");
    CHECK(close(converter(u("DU"), u("mol/m^2"))(1), 4.4615e-4, 1e-5));
    CHECK(close(converter(u("Np"), u("dB"))(1), 20 / std::log(10)));
    // Another reading would be a kibi-tonne
    CHECK_EQ(outcome(shared().try_parse("Kibit")), "unknown_identifier");
}

TEST("Levels of voltage and pressure are those of the square") {
    CHECK(close(converter(u("V^2"), u("dBV"))(100), 20));
    CHECK(close(converter(u("dB_SPL"), u("Pa^2"))(94), 1.0047546, 1e-6));
    CHECK_EQ(outcome(try_converter(u("V"), u("dBV"))), "not_convertible");
}
