#include "check.hpp"

#include <utility>

using namespace test;

namespace {

/// A unit without names. If `d` is empty, it is a new dimension.
udu::Definition def(std::vector<std::string> symbols, std::string d,
                    bool override = false) {
    udu::Definition x;
    x.symbols = std::move(symbols);
    x.def = std::move(d);
    x.override_existing = override;
    return x;
}

}  // namespace

TEST("What changes, and what can be removed") {
    udu::System sys;
    const std::size_t size = sys.entries().size();

    // Only what had another meaning is returned.
    CHECK(sys.install(def({"zza"}, "3 m")).empty());
    CHECK(sys.install(def({"zza"}, "300 cm")).empty());
    CHECK(sys.install(def({"zza", "km"}, "1000 m", true)).size() == 1);
    CHECK_EQ(outcome(sys.try_install(def({"gal"}, "gallon"))),
             "already_defined");
    auto changed = sys.install(def({"gal", "zzgal", "km"}, "gallon", true));
    CHECK_EQ(changed.size(), 2u);
    CHECK_EQ(changed[0].identifier, "gal");
    CHECK_EQ(describe(changed[0].before), "0.01 m/s^2");
    CHECK_EQ(changed[1].identifier, "km");
    CHECK(changed[1].before != sys.parse("km"));

    // Only what was installed can be removed, and all or nothing.
    CHECK(sys.installed("gal") && sys.installed("km") && !sys.installed("m"));
    CHECK(!sys.installed("kgal") && !sys.installed("nothing"));
    CHECK_EQ(outcome(sys.try_remove({"gal", "m"})), "not_installed");
    CHECK_EQ(outcome(sys.try_remove({"gal", "mm"})), "not_installed");
    CHECK_EQ(outcome(sys.try_remove({"gal", "nothing"})), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_remove({"gal", "gal"})), "unknown_identifier");
    CHECK(sys.installed("gal"));
    sys.remove({"gal", "zzgal", "km", "zza"});
    CHECK_EQ(describe(sys.parse("gal")), "0.01 m/s^2");
    CHECK_EQ(describe(sys.parse("km")), "1000 m");
    CHECK_EQ(sys.entries().size(), size);
}

TEST("Units that depend on each other") {
    udu::System sys;
    sys.install(def({"zzb"}, "2 m"));
    sys.install(def({"zzc"}, "3 zzb"));
    CHECK_EQ(outcome(sys.try_remove({"zzb"})), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_remove({"zzb", "zzc"})), "ok");
}

TEST("New dimensions are always different") {
    udu::System sys;
    sys.install(def({"apple"}, ""));
    sys.install(def({"orange"}, ""));
    const udu::Unit apple = sys.parse("apple");
    CHECK(relation(apple, sys.parse("orange")) == udu::Relation::incompatible);
    CHECK_EQ(outcome(sys.try_install(def({"apple"}, ""))), "already_defined");
    sys.remove({"apple"});
    sys.install(def({"apple"}, ""));
    CHECK(relation(apple, sys.parse("apple")) == udu::Relation::incompatible);
    udu::Definition turn = def({"zzturn"}, "");
    turn.dimensionless = true;
    sys.install(turn);
    CHECK(relation(sys.parse("zzturn"), sys.parse("1")) ==
          udu::Relation::same_dimension);
}

TEST("Repeated identifiers count once") {
    udu::System sys;
    udu::Definition twice = def({"zzd", "zzd", "zze"}, "m");
    twice.names = {{"zzd", ""}, {"zzf", ""}, {"zzf", ""}};
    sys.install(twice);
    const udu::Definition& d = sys.lookup("zzd").entry->definition;
    CHECK_EQ(d.symbols.size(), 2u);
    CHECK_EQ(d.names.size(), 1u);
}
