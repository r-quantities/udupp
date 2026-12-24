#include "check.hpp"

#include <utility>

using namespace test;

TEST("Conversion") {
    auto convert = [&](const char* from, const char* to, double x) {
        return converter(u(from), u(to))(x);
    };
    CHECK_EQ(convert("dBm", "W", 30), 1.0);
    CHECK_EQ(convert("W", "dBm", 1), 30.0);
    CHECK_EQ(convert("dBm", "dBW", 3), -27.0);
    CHECK_EQ(convert("dBm", "lg(re W)", 40), 1.0);
    CHECK_EQ(convert("dB", "1", 20), 100.0);
    CHECK_EQ(convert("1", "dB", 100), 20.0);
    CHECK_EQ(convert("lb(re 1)", "1", 10), 1024.0);
    CHECK_EQ(convert("lb(re K)", "degC", 3), 8 - 273.15);
    CHECK_EQ(convert("degC", "lb(re K)", 8 - 273.15), 3.0);
    CHECK(close(convert("ln(re 1)", "dB", 1), 10 / std::log(10)));
    CHECK(close(convert("lg(re mW)", "ln(re W)", 2), std::log(0.1)));
    CHECK(close(convert("dB/m", "ln(re 1)/km", 1), 100 * std::log(10)));
    CHECK(std::isnan(convert("W", "dBm", -1)));
    CHECK_EQ(convert("W", "dBm", 0), -INFINITY);
    CHECK_EQ(outcome(try_converter(u("dBm"), u("V"))), "not_convertible");
    CHECK_EQ(outcome(try_converter(u("dBm"), u("dB"))), "not_convertible");
    CHECK_EQ(outcome(try_converter(u("dB/m"), u("1/m"))), "not_convertible");
    auto c = try_converter(u("lg(re s)"), u("Hz"), {.allow_reciprocal = true});
    CHECK_EQ(outcome(c), "not_convertible");
}

TEST("Kinds, references and differences") {
    CHECK(u("dBm").kind() == udu::Kind::logarithmic);
    CHECK(u("dB").kind() == udu::Kind::linear);
    CHECK(u("dBm") == u("0.1 lg(re 1 mW)") && u("dBm") != u("dBW"));
    CHECK(u("lg(re 1 mW) @ 3") == u("lg(re 1 W)"));  // the same zero
    CHECK(u("lg(re 1) @ 3") == u("lg(re 1000)"));
    CHECK(u("lg(re 1)") == u("B") && u("lg(re m/m)") == u("B"));
    CHECK(u("lb(re 1) @ 0.5") == u("lb(re 2^0.5)"));
    CHECK_EQ(u("dBm").difference().str(), "dB");
    CHECK_EQ(u("dBZ").difference().str(), "dB");
    CHECK_EQ(u("lg(re mW)").difference().str(), "lg(re 1)");
    CHECK_EQ(u("10 ln(re mW)").difference().str(), "10 ln(re 1)");
    CHECK_EQ(u("dB").difference().str(), "dB");
    CHECK_EQ(u("delta_dBm").str(), "dB");
    CHECK_EQ(u("dBm").base().str(), "kg m^2/s^3");
    CHECK_EQ(u("dB/m").base().str(), "ln(re 1)/m");
}

TEST("Products") {
    CHECK(u("dB m/m") == u("dB") && u("dB dB/dB") == u("dB"));
    CHECK_EQ((u("dB") / u("m") * u("m")).str(), "dB");
    CHECK_EQ(outcome(try_multiply(u("dBm"), u("m"))), "level_in_operation");
    CHECK_EQ(outcome(try_multiply(u("2"), u("dBm"))), "level_in_operation");
    CHECK_EQ(outcome(try_divide(u("m"), u("dBm"))), "level_in_operation");
    CHECK_EQ(outcome(try_pow(u("dBm"), 2)), "level_in_operation");
    // The meaning is positive, but its text could not be read
    CHECK_EQ(outcome(try_log(u("-2 degree_west"), 10)), "level_in_operation");
    CHECK_EQ(log(u("2 degree_east"), 10).str(), "lg(re 2 degree_east)");
    CHECK_EQ(outcome(try_pow(u("dBm"), 1)), "ok");
}

TEST("Text") {
    const udu::System& sys = shared();
    const std::pair<const char*, const char*> texts[] = {
        {"log(re: 1 mW)", "lg(re mW)"},
        {"10 lg(re 1 m/s 2)", "10 lg(re 2 m/s)"},
        {"lg(re 1 mW) / 4", "0.25 lg(re mW)"},
        {"-1 lb(re W)", "-1 lb(re W)"},
        {"lg(re 1 mW) @ 3", "lg(re mW) @ 3"},
        {"lg(re degC)", "lg(re delta_degC)"},
        {"dB m-1", "dB/m"},
        {"lg(re 1)/km", "lg(re 1)/km"},
        {"dBm", "dBm"}};
    for (auto [in, out] : texts) {
        CHECK_EQ(u(in).str(), out);
        CHECK(same_expression(sys.parse(u(in).str()), u(in)));
    }
    CHECK_EQ(u("lg(re W/m2)").str({.unicode = true}), "lg(re W/m²)");
}

TEST("Position of the errors") {
    const udu::System& sys = shared();

    struct Bad {
        const char *text, *code;
        std::size_t position, length;
    };

    for (const Bad& b : {Bad{"dBm/Hz", "level_in_operation", 3, 3},
                         {"m dBm", "level_in_operation", 1, 4},
                         {"2/dBm", "level_in_operation", 1, 4},
                         {"dBm^2", "level_in_operation", 0, 5},
                         {"lg(re dBm)", "level_in_operation", 6, 3},
                         {"lg(re dB)", "level_in_operation", 6, 2},
                         {"lg(re degree_west)", "level_in_operation", 6, 11},
                         {"lg(re mW", "syntax", 0, 2}}) {
        auto r = sys.try_parse(b.text);
        CHECK_EQ(outcome(r), b.code);
        if (r)
            continue;
        CHECK_EQ(r.error().position, b.position);
        CHECK_EQ(r.error().length, b.length);
    }
}

TEST("Levels of another database") {
    // A level without a unit for its ratio, and one defined from another
    udu::System other = udu::System::empty();
    CHECK_EQ(outcome(other.try_load("format: 1\nprefixes:\n  - symbols: d\n"
                                    "    value: 0.1\nunits:\n  - symbols: W\n"
                                    "    base: power\n  - symbols: twice\n"
                                    "    def: 2 Bw\n  - symbols: Bw\n"
                                    "    def: lg(re W)\n",
                                    "test")),
             "ok");
    CHECK_EQ(other.parse("dBw").difference().str(), "delta_dBw");
    CHECK(other.parse("delta_dBw") == other.parse("0.1 lg(re 1)"));
    CHECK(other.parse("delta_dBw/W") == other.parse("0.1 lg(re 1)/W"));
    CHECK_EQ(other.parse("delta_dBw/W").str(), "delta_dBw/W");
    CHECK(other.parse("twice") == other.parse("2 lg(re W)"));
}

TEST("Logarithm of a unit") {
    const udu::System& sys = shared();
    auto log = [&](const char* s, double base) {
        auto r = try_log(sys.parse(s), base);
        return r ? r->str() : outcome(r);
    };
    CHECK_EQ(log("mW", 10), "lg(re mW)");
    CHECK_EQ(log("2 m/s", 2), "lb(re 2 m/s)");
    CHECK_EQ(log("m", std::exp(1.0)), "ln(re m)");
    CHECK_EQ(log("1", 10), "lg(re 1)");
    CHECK_EQ(log("degC", 10), sys.parse("lg(re degC)").str());
    CHECK_EQ(log("dBm", 10), "level_in_operation");
    CHECK_EQ(log("dB", 10), "level_in_operation");
    CHECK_EQ(log("-1 m", 10), "level_in_operation");
    CHECK_EQ(log("days since 1970-01-01", 10), "offset_in_operation");
    for (double wrong : {0.0, 1.0, -2.0, double(NAN), double(INFINITY)})
        CHECK_EQ(log("m", wrong), "wrong_base");
    CHECK_EQ(outcome(try_log(udu::Unit(), 10)), "null_unit");
}

TEST("Exponential of a unit") {
    const udu::System& sys = shared();
    // Back to the quantity, for any base
    for (double base : {2.0, 10.0, std::exp(1.0), 3.0, 0.5}) {
        udu::Unit level = try_log(sys.parse("mW"), base).value();
        CHECK(same_expression(sys.parse(level.str()), level));
        auto r = try_exp(level, base);
        CHECK_EQ(outcome(r), "ok");
        CHECK(r && r->str() == "mW" && converter(level, *r)(0) == 1);
        CHECK_EQ(outcome(try_exp(level, 7)), "wrong_base");
    }
    auto r = try_exp(sys.parse("lg(re 2 mW)"), 10);
    CHECK(r && r->str() == "2 mW");
    CHECK_EQ(try_exp(sys.parse("lg(re mW)"), 2).error().message,
             "2 is the wrong base in power operations with 'lg(re mW)': it "
             "must be 10.");
    CHECK_EQ(outcome(try_exp(sys.parse("m"), 10)), "wrong_base");
    CHECK_EQ(outcome(try_exp(sys.parse("B"), INFINITY)), "wrong_base");
    CHECK_EQ(outcome(try_exp(sys.parse("kB"), 10)), "overflow");
    CHECK_EQ(outcome(try_exp(udu::Unit(), 10)), "null_unit");
}
