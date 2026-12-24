#include "check.hpp"

#include <cstdint>

using namespace test;

using udu::Operation;

namespace {

std::vector<udu::Unit> units(const std::vector<const char*>& texts) {
    std::vector<udu::Unit> out;
    for (const char* t : texts)
        out.push_back(u(t));
    return out;
}

/// "km;m;", or the error.
std::string text(const udu::Result<std::vector<udu::Unit>>& r) {
    std::string s = r ? "" : outcome(r);
    if (r)
        for (udu::Unit unit : *r)
            s += unit.str() + ";";
    return s;
}

}  // namespace

TEST("Operations") {
    const udu::System& sys = shared();
    const std::vector<double> x{1, 2, 3, 4}, y{10, 20, 30, 40};
    const std::vector<std::int32_t> i{1, 2, 1, INT32_MIN}, j{1, 1, 2, 1};
    const auto a = units({"km", "m", "s"}), b = units({"m", "cm"});
    const udu::Mixed left{x, i, a, 1}, right{y, j, b, 1};
    std::vector<double> p(4), q(4);
    std::vector<std::int32_t> ids(4);
    udu::Span<double> out(p), out2(q);
    udu::Span<std::int32_t> out_ids(ids);

    CHECK_EQ(outcome(try_convert(left, sys.parse("m"), out)), "ok");
    CHECK(p[0] == 1000 && p[1] == 2 && p[2] == 3000 && std::isnan(p[3]));
    CHECK_EQ(outcome(try_convert(left, sys.parse("s"), out)),
             "not_convertible");

    CHECK_EQ(text(try_multiply(left, right, out, out_ids)), "km m;m^2;cm km;");
    CHECK(p[0] == 10 && p[1] == 40 && p[2] == 90 && std::isnan(p[3]));
    CHECK(ids == std::vector<std::int32_t>({1, 2, 3, udu::missing_id}));
    CHECK_EQ(text(try_divide(left, right, out, out_ids)), "km/m;1;km/cm;");
    CHECK_EQ(p[1], 0.1);
    CHECK_EQ(text(try_combine(left, right, Operation::add, out, out2, out_ids)),
             "km;m;");
    CHECK(p[0] == 1 && q[0] == 0.01 && q[1] == 20 && q[2] == 0.0003);
    CHECK(ids == std::vector<std::int32_t>({1, 2, 1, udu::missing_id}));
    CHECK_EQ(text(try_combine(left, right, Operation::compare, out, out2, {})),
             "");
    CHECK(q[0] == 0.01 && std::isnan(q[3]));
    CHECK_EQ(text(try_combine(left, right, Operation::add, out, out2, {})),
             "size_mismatch");
    CHECK_EQ(text(try_multiply(left, udu::Mixed{y, i, b, 2}, out, out_ids)),
             "m^2;");  // ids 1 and INT32_MIN are out of the range of the second
}

TEST("Each element to its own unit") {
    const std::vector<double> x{1, 2, 3, 4};
    const std::vector<std::int32_t> i{1, 2, 1, INT32_MIN};
    const auto a = units({"km", "m", "s"});
    const udu::Mixed left{x, i, a, 1};
    std::vector<double> p(4);
    udu::Span<double> out(p);
    const auto c = units({"cm", "mm", "min"});
    const std::vector<std::int32_t> to{1, 2, 1, 1};
    CHECK_EQ(outcome(try_convert(left, udu::Mixed{{}, to, c, 1}, out)), "ok");
    CHECK(p[0] == 100000 && p[1] == 2000 && p[2] == 300000 && std::isnan(p[3]));
    auto wrong =
        try_convert(left, udu::Mixed{{}, std::vector{3, 3, 3, 3}, c, 1}, out);
    CHECK_EQ(outcome(wrong), "not_convertible");
    CHECK_EQ(wrong.error().message,
             "The units measure different quantities: cannot convert km into "
             "min.");
    CHECK_EQ(outcome(try_convert(left, udu::Mixed{{}, {}, c, 1}, out)),
             "size_mismatch");
}

TEST("Normal form") {
    // A repeated unit, an unused one, a null one and a wrong id
    auto list = units({"s", "km/h", "m", "km h-1"});
    list.push_back(udu::Unit());
    std::vector<std::int32_t> some{4, 3, 2, 5, 9, 3};
    CHECK_EQ(text(normalize(some, list, 1)), "km/h;m;");
    CHECK(some == std::vector<std::int32_t>(
                      {1, 2, 1, udu::missing_id, udu::missing_id, 2}));
    CHECK_EQ(text(normalize({}, list)), "");
}

TEST("The unit of a sum may come from any side") {
    const auto t = units({"degC", "K"});
    const std::vector<std::int32_t> zero_one{0, 1}, one_zero{1, 0};
    const std::vector<double> z{20, 10};
    std::vector<double> z1(2), z2(2);
    std::vector<std::int32_t> z3(2);
    udu::Span<double> w1(z1), w2(z2);
    udu::Span<std::int32_t> w3(z3);
    CHECK_EQ(text(try_combine(udu::Mixed{z, zero_one, t, 0},
                              udu::Mixed{z, one_zero, t, 0}, Operation::add, w1,
                              w2, w3)),
             "degC;");
    CHECK(z3 == std::vector<std::int32_t>({0, 0}));
    CHECK_EQ(text(try_combine(udu::Mixed{z, zero_one, t, 0},
                              udu::Mixed{z, zero_one, t, 0}, Operation::add, w1,
                              w2, w3)),
             "offset_in_operation");
}

TEST("In place, and with many units") {
    const udu::System& sys = shared();
    // So many units that the table of pairs is sparse
    std::vector<udu::Unit> many;
    std::vector<double> v;
    std::vector<std::int32_t> k;
    for (int n = 0; n < 5000; ++n) {
        many.push_back(sys.parse(std::to_string(n + 1) + " m"));
        v.push_back(n);
        k.push_back(4999 - n);
    }
    udu::Span<double> vs(v);
    udu::Span<std::int32_t> ks(k);
    auto r = try_multiply(udu::Mixed{v, k, many, 0}, udu::Mixed{v, k, many, 0},
                          vs, ks);
    CHECK(r && r->size() == 5000);
    if (r) {
        CHECK((*r)[4999] == sys.parse("m^2") && v[7] == 49 && k[7] == 7);
    }
}
