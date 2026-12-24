#include "check.hpp"

#include <utility>

using namespace test;

namespace {

std::string load(udu::System& sys, const std::string& origin,
                 const std::string& units) {
    return outcome(sys.try_load("format: 1\nunits:\n" + units, origin));
}

/// A unit without names. If `d` is empty, a dimension with its symbol.
udu::Definition def(std::vector<std::string> symbols, std::string d,
                    bool override = false) {
    udu::Definition x;
    x.symbols = std::move(symbols);
    (d.empty() ? x.base : x.def) = d.empty() ? x.symbols[0] : d;
    x.override_existing = override;
    return x;
}

std::string define(udu::System& sys, udu::Definition d) {
    return outcome(sys.try_install(std::move(d)));
}

std::string remove(udu::System& sys, const char* id) {
    return outcome(sys.try_remove({id}));
}

std::string value(const udu::System& sys, const char* from) {
    return describe(sys.parse(from));
}

}  // namespace

TEST("Definitions on top of others") {
    udu::System sys;
    const std::size_t size = sys.entries().size();

    CHECK_EQ(load(sys, "file",
                  "  - symbols: gal\n    def: 2 m\n"
                  "    override: yes\n"),
             "ok");
    CHECK_EQ(define(sys, def({"gal"}, "3 m", true)), "ok");
    CHECK_EQ(define(sys, def({"gal"}, "4 m", true)), "ok");  // instead of 3 m
    CHECK_EQ(value(sys, "gal"), "4 m");
    CHECK_EQ(remove(sys, "gal"), "ok");
    CHECK_EQ(value(sys, "gal"), "2 m");
    CHECK_EQ(remove(sys, "gal"), "not_installed");  // it comes from a file
    CHECK_EQ(value(sys, "gal"), "2 m");
    CHECK_EQ(sys.entries().size(), size + 1);
}

TEST("The same meaning from two origins") {
    udu::System sys;
    const std::size_t size = sys.entries().size();

    // Each one is enough.
    CHECK_EQ(define(sys, def({"zzu"}, "3 m")), "ok");
    CHECK_EQ(load(sys, "file", "  - symbols: zzu\n    def: 300 cm\n"), "ok");
    CHECK_EQ(sys.lookup("zzu").entry->origin, "user");
    CHECK_EQ(remove(sys, "zzu"), "ok");
    CHECK_EQ(sys.lookup("zzu").entry->origin, "file");
    CHECK_EQ(remove(sys, "zzu"), "not_installed");
    CHECK_EQ(sys.entries().size(), size + 1);
}

TEST("Units that depend on the removed one") {
    udu::System sys;
    const std::size_t size = sys.entries().size();

    // Other ways to call a unit keep it, but not units that depend on it.
    CHECK_EQ(define(sys, def({"zza"}, "")), "ok");
    CHECK_EQ(define(sys, def({"zzb"}, "zza")), "ok");
    CHECK_EQ(define(sys, def({"zzc"}, "zza")), "ok");
    CHECK_EQ(remove(sys, "zza"), "ok");
    CHECK(sys.parse("zzb") == sys.parse("zzc"));
    CHECK_EQ(sys.lookup("zzc").entry->definition.symbols[0], "zzb");
    CHECK_EQ(define(sys, def({"zzd"}, "2 zzb")), "ok");
    CHECK_EQ(remove(sys, "zzb"), "unknown_identifier");
    CHECK_EQ(value(sys, "zzd"), "2 zzb");
    CHECK_EQ(outcome(sys.try_remove({"zzb", "zzc", "zzd"})), "ok");
    CHECK_EQ(sys.entries().size(), size);
}

TEST("Units of a file do not move") {
    udu::System sys;
    // Even if they were defined just as the removed one
    CHECK_EQ(load(sys, "base",
                  "  - symbols: zzp\n    def: 2 m\n"
                  "  - symbols: zzq\n    def: zzp\n"),
             "ok");
    CHECK_EQ(define(sys, def({"zzp"}, "5 m", true)), "ok");
    CHECK_EQ(value(sys, "zzq"), "5 m");
    CHECK_EQ(remove(sys, "zzp"), "ok");
    CHECK_EQ(value(sys, "zzp"), "2 m");
    CHECK_EQ(value(sys, "zzq"), "2 m");
}

TEST("A name in another case") {
    udu::System sys;
    // It belongs to the same unit.
    CHECK_EQ(load(sys, "base",
                  "  - names: ZZP\n    def: 2 m\n"
                  "  - names: FOOT|\n    def: 12 inch\n"),
             "ok");
    CHECK_EQ(value(sys, "Foot"), "0.3048 m");
    CHECK_EQ(load(sys, "base",
                  "  - names: foot|feet\n    def: 1 m\n"
                  "    override: yes\n"),
             "ok");
    CHECK_EQ(value(sys, "FOOT"), "m");
}
