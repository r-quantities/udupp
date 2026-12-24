#include "check.hpp"

#include <utility>

using namespace test;

namespace {

udu::Definition def(std::vector<udu::Name> names,
                    std::vector<std::string> symbols, std::string d) {
    udu::Definition x;
    x.names = std::move(names);
    x.symbols = std::move(symbols);
    x.def = std::move(d);
    return x;
}

}  // namespace

TEST("Names and symbols") {
    udu::System sys;
    CHECK_EQ(outcome(sys.try_install(def({"smoot"}, {}, "1.7018 m"))), "ok");
    CHECK_EQ(converter(sys.parse("kilosmoots"), sys.parse("m"))(1), 1701.8);
    CHECK_EQ(outcome(sys.try_install(def({"smoot"}, {}, "2 m"))),
             "already_defined");
    CHECK_EQ(outcome(sys.try_install(def({"SMOOT"}, {}, "2 m"))),
             "already_defined");
    CHECK_EQ(outcome(sys.try_install(def({}, {"m"}, "2 s"))),
             "already_defined");
}

TEST("Identifiers with digits") {
    udu::System sys;
    // Only if they cannot be an exponent
    CHECK_EQ(outcome(sys.try_install(
                 {def({"CO2"}, {}, "1"), def({}, {"ol2"}, "2 s")})),
             "ok");
    CHECK_EQ(sys.parse("mol CO2/m2").str(), "CO2 mol/m^2");
    CHECK_EQ(sys.parse("CO2^2").str(), "CO2^2");
    CHECK_EQ(sys.parse("CO2-1").str(), "1/CO2");
    CHECK(same_expression(sys.parse("CO2²"),
                          sys.parse("CO2 co2^1") * sys.parse("CO2/co2")));
    CHECK_EQ(converter(sys.parse("kCO2"), sys.parse("1"))(1), 1000.0);
    CHECK_EQ(sys.parse("mol2").str(), "mol^2");
    CHECK_EQ(converter(sys.parse("kol2"), sys.parse("s"))(1), 2000.0);
    CHECK_EQ(outcome(sys.try_parse("CO22")), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_install(def({}, {"N2"}, "1"))), "already_defined");
    CHECK_EQ(outcome(sys.try_install(def({}, {"km3"}, "1"))),
             "already_defined");
    CHECK_EQ(outcome(sys.try_install(def({}, {"CO"}, "1"))), "already_defined");
    CHECK_EQ(outcome(sys.try_install(def({}, {"since2"}, "1"))),
             "invalid_database");
    CHECK_EQ(outcome(sys.try_install(def({}, {"2x"}, "1"))),
             "invalid_database");
}

TEST("Wrong definitions") {
    udu::System sys;
    CHECK_EQ(outcome(sys.try_install(def({"per"}, {}, "2 m"))),
             "invalid_database");
    CHECK_EQ(outcome(sys.try_install(
                 {def({"zza"}, {}, "zzb"), def({"zzb"}, {}, "zza")})),
             "circular_definition");
    CHECK_EQ(outcome(sys.try_install(def({"zza"}, {}, "zza"))),
             "circular_definition");
    CHECK_EQ(outcome(sys.try_install(def({"zza"}, {}, "nothing"))),
             "unknown_identifier");
}

TEST("Several at once") {
    udu::System sys;
    // All or nothing
    CHECK_EQ(outcome(sys.try_install(
                 {def({"good"}, {}, "m"), def({"aa"}, {}, "nothing")})),
             "unknown_identifier");
    CHECK_EQ(outcome(sys.try_parse("good")), "unknown_identifier");
    // Any order
    CHECK_EQ(outcome(sys.try_install({def({"first"}, {}, "2 second_one"),
                                      def({"second_one"}, {}, "3 m")})),
             "ok");
    CHECK_EQ(converter(sys.parse("first"), sys.parse("m"))(1), 6.0);
}

TEST("Override") {
    udu::System sys;
    udu::Unit old_foot = sys.parse("ft");
    // Old units keep their meaning, and so do the other spellings.
    auto foot = def({}, {"ft"}, "1 m");
    foot.override_existing = true;
    CHECK_EQ(outcome(sys.try_install(foot)), "ok");
    CHECK_EQ(converter(sys.parse("ft"), sys.parse("m"))(1), 1.0);
    CHECK_EQ(converter(old_foot, sys.parse("m"))(1), 0.3048);
    CHECK_EQ(converter(sys.parse("feet"), sys.parse("m"))(1), 0.3048);
    CHECK(!same_expression(old_foot, sys.parse("ft")));
    CHECK_EQ(outcome(sys.try_install(def({}, {"ft"}, "2 m"))),
             "already_defined");
}

TEST("Remove") {
    udu::System sys;
    sys.install(def({"smoot"}, {}, "1.7018 m"));
    CHECK_EQ(outcome(sys.try_remove({"smoot"})), "ok");
    CHECK_EQ(outcome(sys.try_parse("smoots")), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_remove({"smoot"})), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_remove({"kelvin"})), "not_installed");
}

TEST("A new dimension") {
    udu::System sys;
    udu::Definition person;
    person.names = {{"person", "people"}};
    person.base = "people";
    CHECK_EQ(outcome(sys.try_install(person)), "ok");
    CHECK_EQ(sys.parse("kilopeople/km2").base().str(), "person/m^2");
}

TEST("Look up") {
    udu::System sys;
    CHECK(sys.lookup("Pa").hidden &&
          sys.lookup("Pa").entry->definition.names[0].singular == "pascal");
    CHECK(sys.lookup("foot").entry->definition.names.back() ==
          udu::Name("foot", "feet"));
    CHECK(sys.lookup("percent").entry->definition.names[0].plural == "");
    CHECK(!sys.lookup("meter").entry->definition.names[0].plural);
    udu::Definition bar;
    bar.names = {"one|many"};  // only in files
    bar.def = "2 m";
    CHECK_EQ(outcome(sys.try_install(bar)), "invalid_database");
    CHECK_EQ(std::string(sys.lookup("km").prefix), "k");
    CHECK(!sys.lookup("nothing").entry);
    CHECK_EQ(sys.lookup("m").entry->origin, "built-in");
}

TEST("An empty system") {
    udu::System none = udu::System::empty();
    CHECK_EQ(outcome(none.try_parse("m")), "unknown_identifier");
    CHECK_EQ(none.parse("10^3").str(), "1000");
}
