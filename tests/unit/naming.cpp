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
    CHECK_EQ(text("km/hr"), "km/h");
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

TEST("Names instead of symbols") {
    udu::System sys;
    auto text = [&](const char* s) {
        return with_names(sys.parse(s)).str();
    };
    CHECK_EQ(text("km/s"), "kilometer/second");
    CHECK_EQ(text("3 kg m^2/h"), "3 kilogram meter^2/hour");
    CHECK_EQ(text("metre m^(1/2)"), "meter^(1/2) metre");
    CHECK_EQ(text("\u00b5m"), "micrometer");
    CHECK_EQ(text("kmetre"), "kilometre");
    CHECK_EQ(text("delta_\u00b0C"), "delta_degree_Celsius");
    CHECK_EQ(text("J/\u00b0C"), "joule/degree_Celsius");
    // Nothing to change
    CHECK_EQ(text("kilometres"), "kilometres");
    CHECK_EQ(text("dBm"), "dBm");
    CHECK_EQ(text("1"), "1");
    CHECK_EQ(text("d since 1970-01-01"), sys.parse("d since 1970-01-01").str());
    CHECK(!with_names(udu::Unit()));
}

TEST("From symbols to names and back") {
    udu::System sys;
    int wrong = 0;
    for (const udu::Entry& e : sys.entries())
        for (const char* prefix : {"", "k", "micro"})
            for (std::string s : e.definition.symbols) {
                const auto u = sys.try_parse(prefix + s);
                if (!u)
                    continue;
                const udu::Unit symbol = with_symbols(*u);
                const udu::Unit name = with_names(symbol);
                if (name != *u || !same_expression(with_names(name), name)) {
                    std::cerr << prefix + s << ": " << name.str() << '\n';
                    ++wrong;
                }
            }
    CHECK_EQ(wrong, 0);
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
