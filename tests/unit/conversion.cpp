#include "check.hpp"

#include <numbers>
#include <utility>

using namespace test;

TEST("One value") {
    CHECK(converter(u("N m"), u("J")).is_identity());
    CHECK_EQ(converter(u("cm"), u("m"))(7), 0.07);
    CHECK_EQ(converter(u("km"), u("m"))(1.1), 1100.0);
    CHECK_EQ(converter(u("degree"), u("rad"))(180), std::numbers::pi);
    CHECK_EQ(converter(u("degree_west"), u("degree_east"))(5), -5.0);
    CHECK_EQ(outcome(try_converter(u("m"), u("s"))), "not_convertible");
    CHECK_EQ(outcome(try_converter(u("s"), u("Hz"))), "reciprocal_only");
    CHECK_EQ(converter(u("ms"), u("Hz"), {.allow_reciprocal = true})(4), 250.0);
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
                        {"degC", "K"},
                        {"dBm", "W"},
                        {"W", "dBm"},
                        {"lb(re 1 W)", "mW"},
                        {"mW", "ln(re 1 W)"},
                        {"dBm", "lb(re 1 W)"},
                        {"ms", "Hz"},
                        {"degree_west", "degree_east"}}) {
        auto c = converter(u(a), u(b), {.allow_reciprocal = true});
        c(in, std::span<double>(out));
        auto same = in;
        c(same, std::span<double>(same));
        for (std::size_t i = 0; i < in.size(); ++i) {
            const double one = c(in[i]);
            CHECK(out[i] == one || (std::isnan(out[i]) && std::isnan(one)));
            CHECK(same[i] == one || (std::isnan(same[i]) && std::isnan(one)));
        }
    }
    converter(u("degC"), u("degF"))(f, std::span<float>(g));
    CHECK(g[0] == 32 && g[1] == 68 && g[2] == -40);
    in = {0, 30, -10};
    converter(u("dBm"), u("W"))(in, std::span<double>(in));
    CHECK(close(in[0], 1e-3) && close(in[1], 1) && close(in[2], 1e-4));
    converter(u("W"), u("dBm"))(in, std::span<double>(in));
    CHECK(close(in[0], 0) && close(in[1], 30) && close(in[2], -10));
    f = {4, 0.5, -10};
    converter(u("ms"), u("Hz"), {.allow_reciprocal = true})(
        f, std::span<float>(g));
    CHECK(g[0] == 250 && g[1] == 2000 && g[2] == -100);
    bool thrown = false;
    try {
        converter(u("km"), u("m"))(in, std::span<double>(out.data(), 2));
    } catch (const udu::Exception& e) {
        thrown = e.error().code == udu::Errc::size_mismatch;
    }
    CHECK(thrown);
}
