#include "check.hpp"

#include <unordered_map>

using namespace test;

TEST("Equality, products and quotients") {
    CHECK(u("N m") == u("J"));
    CHECK(!same_expression(u("N m"), u("J")));
    CHECK(same_expression(u("km/h"), u("km h-1")));
    CHECK(same_expression(u("kg m"), u("m*kg")));
    CHECK(u("ft") == u("0.3048 m"));
    CHECK(u("Bq") == u("Hz"));
    CHECK(u("km") != u("m"));
    CHECK(pow(pow(u("m"), udu::Rational(1, 3)), 3) == u("m"));
    CHECK(pow(u("km^0.5"), 2) == u("km"));
    CHECK_EQ((u("km") / u("h")).str(), "km/h");
    CHECK_EQ((u("km") / u("h") * u("h")).str(), "km");
    CHECK_EQ((u("m") / u("km")).str(), "m/km");
    CHECK_EQ(outcome(try_pow(u("degree_west"), udu::Rational(1, 2))),
             "overflow");  // -1 degree_east
    CHECK_EQ(outcome(try_pow(u("-1 m"), udu::Rational(1, 2))), "overflow");
}

TEST("Numerator and denominator") {
    // Any unit is its numerator over its denominator.
    const char* parts[][3] = {{"J/kg/K", "J", "K kg"},
                              {"3 m/(1.73 s^(1/2))", "(3/1.73) m", "s^(1/2)"},
                              {"1/s", "1", "s"},
                              {"km", "km", "1"},
                              {"1", "1", "1"},
                              {"W/degC", "W", "delta_degC"},
                              {"degC", "degC", "1"},
                              {"dBm", "dBm", "1"}};
    for (const auto& p : parts) {
        const udu::Unit x = u(p[0]);
        CHECK(same_expression(x.numerator(), u(p[1])));
        CHECK_EQ(x.denominator().str(), p[2]);
        if (x.kind() == udu::Kind::linear)
            CHECK(same_expression(x.numerator() / x.denominator(), x));
    }
    CHECK(!udu::Unit().numerator() && !udu::Unit().denominator());

    // The whole is in range, but not one of its parts
    auto overflows = [](auto part) {
        try {
            part();
        } catch (const udu::Exception& e) {
            return e.error().code == udu::Errc::overflow;
        }
        return false;
    };
    const udu::Unit above = u("Gm^-200000000 Tm^170000000 Zm^90000000");
    const udu::Unit below = pow(above, -1);
    CHECK(overflows([&] { return above.numerator(); }));
    CHECK(overflows([&] { return below.denominator(); }));
    CHECK_EQ(above.denominator().str(), "Gm^200000000");
}

TEST("Powers with a double") {
    CHECK_EQ(pow(u("m"), 0.5).str(), "m^(1/2)");
    CHECK_EQ(pow(u("m"), -2.0).str(), "1/m^2");
    CHECK_EQ(outcome(try_pow(u("m"), 0.7512345)), "overflow");
    CHECK_EQ(outcome(try_pow(u("m"), double(NAN))), "overflow");
    CHECK_EQ(pow(u("1"), 0.7512345).str(), "1");
    CHECK_EQ(pow(u("1"), double(NAN)).str(), "1");
    CHECK_EQ(outcome(try_pow(u("dBm"), 0.5)), "level_in_operation");
    CHECK_EQ(outcome(try_pow(udu::Unit(), 0.5)), "null_unit");
}

TEST("Base units and terms") {
    CHECK_EQ(u("J").base().str(), "kg m^2/s^2");
    CHECK_EQ(u("degF").base().str(), "K");
    CHECK_EQ(u("J").base().terms().size(), 3u);
    CHECK_EQ(u("km/h").terms().size(), 2u);
    CHECK(u("km/h").terms()[0].symbol == "h" &&
          u("km/h").terms()[1].symbol == "km");
}

TEST("Simplification") {
    auto simple = [&](const char* s) {
        auto r = simplify(u(s));
        return std::to_string(converter(u(s), r)(1)) + " " + r.str();
    };
    CHECK_EQ(simple("m/km"), "0.001000 1");
    CHECK_EQ(simple("J/N"), "1.000000 J/N");
    CHECK_EQ(simple("km2/m"), "1000.000000 km");
    CHECK_EQ(simple("km/m2"), "1000.000000 1/m");
    CHECK_EQ(simple("Hz/Bq"), "1.000000 1");
    CHECK_EQ(simple("degC"), "1.000000 degC");
}

TEST("Units as keys") {
    std::unordered_map<udu::Unit, int> n;
    for (const char* text : {"J", "N m", "kg m^2/s^2", "m", "1000 mm", "K"})
        ++n[u(text)];
    ++n[udu::Unit()];
    CHECK_EQ(n.size(), 4u);
    CHECK_EQ(n[u("W s")], 3);
    CHECK_EQ(n[u("m")], 2);
    CHECK_EQ(n[udu::Unit()], 1);
}

TEST("Relations") {
    CHECK(relation(u("s"), u("Hz")) == udu::Relation::reciprocal);
    CHECK(relation(u("rad"), u("1")) == udu::Relation::same_dimension);
    CHECK(relation(u("m"), u("s")) == udu::Relation::incompatible);
    CHECK(relation(u("m"), udu::Unit()) == udu::Relation::incompatible);
}

TEST("Operands that cannot be used") {
    CHECK_EQ(outcome(try_multiply(u("m"), udu::Unit())), "null_unit");
    udu::System other;
    CHECK_EQ(outcome(try_multiply(u("m"), other.parse("m"))),
             "different_systems");
    CHECK_EQ(outcome(try_pow(u("1e200 m"), 2)), "overflow");
    CHECK_EQ(outcome(try_pow(u("m^1000000"), 1000000)), "overflow");
}
