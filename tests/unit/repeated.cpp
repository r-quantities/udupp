#include "check.hpp"

using namespace test;

namespace {

std::string load(udu::System& sys, const std::string& units) {
    return outcome(sys.try_load("format: 1\n" + units, "mine"));
}

double factor(const udu::System& sys, const char* from, const char* to) {
    return converter(sys.parse(from), sys.parse(to))(1);
}

}  // namespace

TEST("The same meaning has no effect") {
    udu::System sys;
    const std::string smoot = "units:\n  - names: smoot\n    def: 1.702 m\n";
    CHECK_EQ(load(sys, smoot), "ok");
    const std::size_t size = sys.entries().size();
    CHECK_EQ(load(sys, smoot), "ok");
    CHECK_EQ(load(sys, "units:\n  - names: foot|feet\n    def: 12 inch\n"),
             "ok");
    CHECK_EQ(load(sys, "units:\n  - symbols: km\n    def: 1000 m\n"), "ok");
    CHECK_EQ(load(sys, "units:\n  - symbols: m\n    base: length\n"), "ok");
    CHECK_EQ(load(sys, "prefixes:\n  - symbols: k\n    value: 1000\n"), "ok");
    CHECK_EQ(sys.entries().size(), size);
    CHECK_EQ(sys.lookup("foot").entry->origin, "built-in");
}

TEST("New identifiers are added") {
    udu::System sys;
    CHECK_EQ(load(sys,
                  "units:\n  - names: [foot|feet, pie]\n    def: 12 inch\n"
                  "  - names: [meter, metro]\n    base: length\n"
                  "prefixes:\n  - names: [kilo, quilo]\n    value: 1e3\n"),
             "ok");
    CHECK_EQ(factor(sys, "pies", "ft"), 1.0);
    CHECK_EQ(factor(sys, "quilometro", "m"), 1000.0);
}

TEST("Another meaning is an error") {
    udu::System sys;
    // Also for prefixed units, and nothing is
    // loaded.
    CHECK_EQ(load(sys,
                  "units:\n  - symbols: zzz\n    def: m\n"
                  "  - symbols: gal\n    def: gallon\n"),
             "already_defined");
    CHECK_EQ(outcome(sys.try_parse("zzz")), "unknown_identifier");
    CHECK_EQ(load(sys, "units:\n  - symbols: km\n    def: 3 m\n"),
             "already_defined");
    CHECK_EQ(load(sys, "units:\n  - symbols: m\n    base: money\n"),
             "already_defined");
    CHECK_EQ(load(sys, "prefixes:\n  - symbols: k\n    value: 1024\n"),
             "already_defined");
}

TEST("Another meaning on purpose") {
    udu::System sys;
    const std::string gal =
        "units:\n  - symbols: gal\n    def: gallon\n    override: yes\n";
    CHECK_EQ(load(sys, gal), "ok");
    CHECK_EQ(load(sys, gal), "ok");
    CHECK_EQ(factor(sys, "gal", "gallon"), 1.0);
    CHECK_EQ(
        load(sys, "units:\n  - symbols: km\n    def: 3 m\n    override: yes\n"),
        "ok");
    CHECK_EQ(factor(sys, "km", "m"), 3.0);
}

TEST("Removed and installed again") {
    udu::System sys;
    udu::Definition d;
    d.names = {"zzr"};
    d.def = "1 m";
    sys.install(d);
    d.def = "2 m";
    sys.remove({"zzr"});
    sys.install(d);
    CHECK_EQ(factor(sys, "zzr", "m"), 2.0);
}
