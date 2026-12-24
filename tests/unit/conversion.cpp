#include "check.hpp"

#include <utility>

using namespace test;

TEST("One value") {
    CHECK(converter(u("N m"), u("J")).is_identity());
    CHECK_EQ(converter(u("cm"), u("m"))(7), 0.07);
    CHECK_EQ(converter(u("km"), u("m"))(1.1), 1100.0);
    CHECK_EQ(converter(u("degree"), u("rad"))(180), M_PI);
    CHECK_EQ(converter(u("degree_west"), u("degree_east"))(5), -5.0);
    CHECK_EQ(outcome(try_converter(u("m"), u("s"))), "not_convertible");
    CHECK_EQ(outcome(try_converter(u("s"), u("Hz"))), "reciprocal_only");
    udu::ConvertOptions reciprocal;
    reciprocal.allow_reciprocal = true;
    CHECK_EQ(converter(u("ms"), u("Hz"), reciprocal)(4), 250.0);
    CHECK_EQ(outcome(try_converter(u("1e300 m"), u("1e-300 m"))), "overflow");
    CHECK_EQ(converter(u("degC"), u("degF")).expression("T"), "1.8*T + 32");
}

TEST("Arrays") {
    std::vector<double> in{0, 1, -40, 1e300, NAN, INFINITY}, out(in.size());
    std::vector<float> f{0, 20, -40}, g(3);
    for (auto [a, b] : {std::pair("degC", "degF"),
                        {"km", "m"},
                        {"m", "km"},
                        {"mile", "m"},
                        {"m", "m"},
                        {"degC", "K"}}) {
        auto c = converter(u(a), u(b));
        c(in, udu::Span<double>(out));
        for (std::size_t i = 0; i < in.size(); ++i)
            CHECK(out[i] == c(in[i]) ||
                  (std::isnan(out[i]) && std::isnan(c(in[i]))));
        auto same = in;
        c(same, udu::Span<double>(same));
        CHECK(std::equal(out.begin(), out.begin() + 4, same.begin()));
    }
    converter(u("degC"), u("degF"))(f, udu::Span<float>(g));
    CHECK(g[0] == 32 && g[1] == 68 && g[2] == -40);
    bool thrown = false;
    try {
        converter(u("km"), u("m"))(in, udu::Span<double>(out.data(), 2));
    } catch (const udu::Exception& e) {
        thrown = e.error().code == udu::Errc::size_mismatch;
    }
    CHECK(thrown);
}
