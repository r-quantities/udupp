#include "check.hpp"

#include <sstream>

using namespace test;

using udu::Operation;

namespace {

const Operation add = Operation::add, subtract = Operation::subtract,
                compare = Operation::compare;

/// "result unit: left, right" for the amounts x and y, or the error.
std::string sum(const char* a, const char* b, Operation op, double x = 1,
                double y = 1) {
    auto c = try_combine(u(a), u(b), op);
    if (!c)
        return outcome(c);
    std::ostringstream s;
    s << c->unit.str() << ": " << c->left(x) << ", " << c->right(y);
    return s.str();
}

}  // namespace

TEST("Linear units and offsets") {
    CHECK_EQ(sum("m", "km", add), "m: 1, 1000");
    CHECK_EQ(sum("km", "m", subtract, 1, 500), "km: 1, 0.5");
    CHECK_EQ(sum("degC", "K", add, 20, 10), "degC: 20, 10");
    CHECK_EQ(sum("K", "degC", add, 10, 20), "degC: 10, 20");
    CHECK_EQ(sum("degC", "delta_degF", add, 20, 9), "degC: 20, 5");
    CHECK_EQ(sum("degC", "K", subtract, 20, 283.15), "degC: 20, 283.15");
    CHECK_EQ(sum("degC", "degF", subtract, 20, 50), "delta_degC: 20, 10");
    CHECK_EQ(sum("degC", "degC", add), "offset_in_operation");
    CHECK_EQ(sum("K", "degC", subtract), "offset_in_operation");
    CHECK_EQ(sum("degC", "K", compare, 20, 300), ": 20, 26.85");
}

TEST("Levels") {
    CHECK_EQ(sum("dBm", "dB", add, 30, 3), "dBm: 30, 3");
    CHECK_EQ(sum("dB", "dBm", add, 3, 30), "dBm: 3, 30");
    CHECK_EQ(sum("dBm", "dBW", subtract, 30, -3), "dB: 30, 27");
    CHECK_EQ(sum("dBm", "dBm", add), "level_in_operation");
    CHECK_EQ(sum("dB", "dBm", subtract), "level_in_operation");
    CHECK_EQ(sum("dBm", "W", add), "not_convertible");
    CHECK_EQ(sum("dBm", "1", add), "not_convertible");
    CHECK_EQ(sum("dB", "1", add), "not_convertible");
    CHECK_EQ(sum("dB", "lg(re 1)", add), "dB: 1, 10");
    CHECK_EQ(sum("dBm", "W", compare, 30, 1), ": 30, 30");
    CHECK_EQ(sum("dBm", "dBV", subtract), "not_convertible");
    CHECK_EQ(sum("lg(re K)", "degC", subtract), "not_convertible");
}

TEST("Dates") {
    CHECK_EQ(sum("days since 2000-01-01", "h", add, 1, 12),
             "days since 2000-01-01: 1, 0.5");
    CHECK_EQ(
        sum("days since 2000-01-01", "h since 2000-01-02", subtract, 3, 12),
        "days: 3, 1.5");
    CHECK_EQ(sum("days since 2000-01-01", "days since 2000-01-01", add),
             "offset_in_operation");
    CHECK_EQ(sum("days since 2000-01-01", "days", compare), "not_convertible");
}

TEST("Reciprocals, other dimensions and null units") {
    const udu::System& sys = shared();
    CHECK_EQ(sum("s", "Hz", add), "not_convertible");
    CHECK_EQ(sum("s", "Hz", compare), "reciprocal_only");
    CHECK_EQ(sum("m", "s", add), "not_convertible");
    CHECK_EQ(sum("rad", "1", add), "rad: 1, 1");
    CHECK_EQ(outcome(try_combine(sys.parse("m"), udu::Unit(), add)),
             "null_unit");
}
