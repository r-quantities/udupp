#include "exact.hpp"
#include "check.hpp"

#include <cstdint>
#include <cstdlib>
#include <numbers>
#include <random>

using namespace test;
using namespace udu::detail;

TEST("Decimal literals give the nearest double") {
    // As strtod
    std::mt19937_64 random(1);
    int wrong = 0;
    for (int i = 0; i < 20000; ++i) {
        std::uint64_t digits = random() >> (random() % 60);
        if (digits == 0)
            continue;
        std::string s = std::to_string(digits) + "e" +
                        std::to_string(static_cast<int>(random() % 600) - 310);
        double expected = std::strtod(s.c_str(), nullptr);
        Decimal d = read_decimal(s);
        if (d.status != Decimal::Status::ok)
            continue;
        wrong += to_double(from_decimal(d)) != expected;
        Decimal again = read_decimal(to_text(d));
        wrong += again.digits != d.digits || again.exponent != d.exponent;
    }
    CHECK_EQ(wrong, 0);
    CHECK_EQ(to_double(from_decimal(read_decimal("5e-324"))), 5e-324);
    CHECK_EQ(to_double(from_decimal(read_decimal("2.4703282292062327e-324"))),
             0.0);
    CHECK_EQ(to_double(from_decimal(read_decimal("2.4703282292062328e-324"))),
             5e-324);
    CHECK(std::isinf(to_double(from_decimal(read_decimal("1e309")))));
    CHECK(read_decimal("18446744073709551615").status == Decimal::Status::ok);
    CHECK(read_decimal("18446744073709551616").status ==
          Decimal::Status::too_long);
    CHECK(read_decimal("0.000").status == Decimal::Status::zero);
}

TEST("Factors multiply back to the number") {
    for (std::uint64_t n : {1ull, 2ull, 97ull, 65536ull, 999999000001ull,
                            18446744073709551557ull, 18446744030759878681ull,
                            // Products of two primes of 32 bits
                            18446743979220271189ull, 9223372041149743103ull,
                            66049ull, 3215031751ull}) {
        std::uint64_t product = 1;
        for (const Power& p : from_integer(n).powers)
            for (int k = 0; k < p.exp.num; ++k)
                product *= p.base;
        CHECK_EQ(product, n);
    }
}

TEST("Large powers") {
    auto power = [](std::uint64_t base, std::int32_t exp) {
        Magnitude m;
        m.powers.push(base, exp);
        return m;
    };
    const std::uint64_t a = 18446744073709551533ull,
                        b = 18446744073709551557ull;
    CHECK(std::isinf(to_double(power(b, 19999))));
    CHECK_EQ(to_double(power(b, -19999)), 0.0);
    // (b/a)^n, which is almost 1
    auto ratio = [&](std::int32_t n) {
        Magnitude m = power(a, -n);
        m.powers.push(b, n);
        return to_double(m);
    };
    CHECK(close(ratio(200), 1, 1e-15));
    // Estimated with long double, which is only a double in some platforms
    CHECK(close(ratio(19999), 1, 1e-9));
}

TEST("Simplest fraction equal to a double") {
    int wrong = 0;
    CHECK_EQ(outcome(to_rational(0.7512345)), "overflow");
    CHECK_EQ(outcome(to_rational(NAN)), "overflow");
    CHECK_EQ(outcome(to_rational(std::numbers::pi)), "overflow");
    for (int q = 1; q <= 300; ++q)
        for (int p : {-7, 0, 1, q - 1, 2 * q + 1}) {
            auto r = to_rational(static_cast<double>(p) / q);
            if (!r || *r != udu::Rational(p, q))
                ++wrong;
        }
    CHECK_EQ(wrong, 0);
    CHECK(*to_rational(2.53) == udu::Rational(253, 100));
}
