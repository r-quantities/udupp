#include "check.hpp"

using namespace test;

TEST("Symbols instead of names") {
    udu::System sys;
    auto text = [&](const char* s) {
        return with_symbols(sys.parse(s)).str();
    };
    CHECK_EQ(text("kilometres per second"), "km/s");
    CHECK_EQ(text("3 kilogram meter^2/hour"), "3 kg m^2/h");
    CHECK_EQ(text("meter m^(1/2)"), "m^(3/2)");
    CHECK_EQ(text("dekameter"), "dam");
    // Synonyms, points and their differences
    CHECK_EQ(text("celsius"), "\u00b0C");
    CHECK_EQ(text("delta_celsius"), "delta_\u00b0C");
    CHECK_EQ(text("joule/celsius"), "J/\u00b0C");
    // Nothing to change
    CHECK_EQ(text("\u00b0F"), "\u00b0F");
    CHECK_EQ(text("fortnight"), "fortnight");
    CHECK_EQ(text("milliarcsecond"), "milliarcsecond");  // not m"
    CHECK_EQ(text("100"), "100");
    CHECK_EQ(text("99 @ 10"), "99 @ 10");
    CHECK_EQ(text("days since 1970-01-01"),
             sys.parse("days since 1970-01-01").str());
    CHECK_EQ(text("lg(re 1 milliwatt)"), "lg(re milliwatt)");
    CHECK(!with_symbols(udu::Unit()));
}

TEST("A symbol with another meaning") {
    udu::System sys;
    udu::Unit metre = sys.parse("metre");
    udu::Definition m;
    m.symbols = {"m"};
    m.def = "2 s";
    m.override_existing = true;
    CHECK_EQ(outcome(sys.try_install(m)), "ok");
    CHECK_EQ(with_symbols(metre).str(), "metre");
}

TEST("Units with a name") {
    udu::System sys;
    auto text = [&](const char* s) {
        return named(sys.parse(s)).str();
    };
    CHECK_EQ(text("kg m^2/s^2"), "J");
    CHECK_EQ(text("m kg/s^2"), "N");
    CHECK_EQ(text("1000 g"), "kg");
    CHECK_EQ(text("m/s"), "m/s");
    CHECK_EQ(text("1"), "1");
    CHECK_EQ(text("dBm"), "dBm");
    CHECK_EQ(text("K @ 273.15"), "K @ 273.15");
    CHECK(!named(udu::Unit()));
}

TEST("A name that is installed and removed") {
    udu::System sys;
    udu::Unit speed = sys.parse("m/s");
    udu::Definition d;
    d.symbols = {"vel"};
    d.def = "m/s";
    CHECK_EQ(outcome(sys.try_install(d)), "ok");
    CHECK_EQ(named(speed).str(), "vel");
    CHECK_EQ(outcome(sys.try_remove({"vel"})), "ok");
    CHECK_EQ(named(speed).str(), "m/s");
}
