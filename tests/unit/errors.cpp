#include "check.hpp"

#include <cstdint>

using namespace test;

TEST("Position, length and suggestion") {
    const udu::System& sys = shared();

    struct Case {
        const char *text, *code;
        std::size_t position, length;
        const char* suggestion;
    };

    const Case cases[] = {{"kg m -2", "syntax", 5, 1, ""},
                          {"m/foo", "unknown_identifier", 2, 3, "foot"},
                          {"KPA", "unknown_identifier", 0, 3, "kPa"},
                          {"J/(kg K", "syntax", 2, 1, ""},
                          {"m\xb2", "invalid_utf8", 1, 1, ""},
                          {"5 lbs", "unknown_identifier", 2, 3, "lb"},
                          {"m2²", "syntax", 2, 2, ""},
                          {"m^(1/0)", "syntax", 4, 2, ""},
                          {"m^99999999999", "overflow", 1, 12, ""},
                          {"0 m", "syntax", 0, 1, ""}};
    for (const Case& c : cases) {
        auto r = sys.try_parse(c.text);
        CHECK_EQ(outcome(r), c.code);
        if (r)
            continue;
        CHECK_EQ(r.error().position, c.position);
        CHECK_EQ(r.error().length, c.length);
        CHECK_EQ(r.error().suggestion, c.suggestion);
    }
}

TEST("Strange texts") {
    const udu::System& sys = shared();
    CHECK_EQ(outcome(sys.try_parse(std::string(100000, '('))), "syntax");
    CHECK_EQ(outcome(sys.try_parse(std::string("m\0s", 3))), "syntax");
    std::string open(90, '('), closed(90, ')');
    CHECK_EQ(outcome(sys.try_parse(open + "m" + closed)), "ok");
}

TEST("Functions that throw") {
    CHECK_EQ(log(u("mW"), 10).str(), "lg(re mW)");
    CHECK_EQ(exp(u("lg(re mW)"), 10).str(), "mW");
    CHECK_EQ(combine(u("degC"), u("K"), udu::Operation::add).unit.str(),
             "degC");
    std::vector<double> x = {1, 2}, y(2), z(2);
    std::vector<std::int32_t> id = {0, 1}, out(2);
    std::vector<udu::Unit> list = {u("km"), u("m")};
    const udu::Mixed a = {x, id, list};
    convert(a, u("m"), y);
    CHECK(y == (std::vector<double>{1000, 2}));
    convert(a, a, y);
    CHECK(y == x);
    CHECK_EQ(multiply(a, a, y, out)[1].str(), "m^2");
    CHECK_EQ(divide(a, a, y, out)[0].str(), "1");
    CHECK_EQ(combine(a, a, udu::Operation::add, y, z, out)[0].str(), "km");
    udu::System other;
    other.load("format: 1\nunits:\n  - symbols: zz\n    def: 2 m\n", "text");
    CHECK_EQ(converter(other.parse("zz"), other.parse("m"))(1), 2.0);
    auto thrown = [&](auto f) {
        try {
            f();
        } catch (const udu::Exception& e) {
            return e.error().code;
        }
        return udu::Errc::syntax;
    };
    CHECK(thrown([&] { convert(a, u("s"), y); }) == udu::Errc::not_convertible);
    CHECK(thrown([&] { other.load_file("/nothing"); }) ==
          udu::Errc::invalid_database);
}
