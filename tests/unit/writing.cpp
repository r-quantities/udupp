#include "check.hpp"

#include <utility>

using namespace test;

TEST("Canonical text") {
    const udu::System& sys = shared();
    const std::pair<const char*, const char*> texts[] = {
        {"", "1"},
        {"s-1", "1/s"},
        {"J/kg/K", "J/(K kg)"},
        {"J/kg K", "J K/kg"},
        {"1000 m/h", "1000 m/h"},
        {"2*3 m", "6 m"},
        {"(1/3) m", "m/3"},
        {"2/3 (s/m)", "2 m/(3 s)"},
        {"1/3 s", "1/(3 s)"},
        {"(1/3) lg(re W)", "(1/3) lg(re W)"},
        {"ml/min/(1.73 m^2)", "ml/(1.73 m^2 min)"},
        {"1/s 2", "2/s"},
        {"m^2.5", "m^(5/2)"},
        {"m^(-1/2)", "1/m^(1/2)"},
        {"1e30 m", "1e30 m"},
        {"0.001", "0.001"},
        {"(2 m)^0.5", "2^(1/2) m^(1/2)"},
        {"-1 m", "-1 m"},
        {"degC", "degC"},
        {"W/degC", "W/degC"},
        {"2 degC", "2 degC"},
        {"1 degC", "delta_degC"},
        {"K @ 273.15", "K @ 273.15"},
        {"degC @ 5", "degC @ 5"},
        {"m**2", "m^2"},
        {"m²·s⁻¹", "m^2/s"},
        {"K @ -2.5", "K @ -2.5"}};
    for (auto [in, out] : texts) {
        CHECK_EQ(u(in).str(), out);
        CHECK(same_expression(sys.parse(u(in).str()), u(in)));
    }
}

TEST("Formats") {
    udu::Format f;
    f.unicode = true;
    CHECK_EQ(u("W m-2 K-1").str(f), "W/(K m²)");
    f.negative_exponents = true;
    CHECK_EQ(u("W m-2 K-1").str(f), "W K⁻¹ m⁻²");
    CHECK_EQ(u("s-1").str(f), "s⁻¹");
    f.separator = "·";
    CHECK_EQ(u("5 N m").str(f), "5·N·m");
    f = {};
    f.caret = false;
    CHECK_EQ(u("m2/s2").str(f), "m2/s2");
    CHECK_EQ(u("m2/(s2 K^(1/2))").str(f), "m2/(K^(1/2) s2)");
    f.negative_exponents = true;
    CHECK_EQ(u("3 m2/s").str(f), "3 m2 s-1");
    f.unicode = true;
    CHECK_EQ(u("m2/s").str(f), "m² s⁻¹");
}

TEST("Formats with quotes") {
    udu::Format f;
    f.quote = "`";
    f.separator = "*";
    CHECK_EQ(u("3 m2/(2.5 s kg)").str(f), "1.2*`m`^2/(`kg`*`s`)");
    CHECK_EQ(u("m/(1.73 s)").str(f), "`m`/(1.73*`s`)");
    CHECK_EQ(u("lg(re 2 mW)").str(f), "`lg(re 2 mW)`");
    CHECK_EQ(u("lg(re 1)/(2 km h)").str(f), "0.5*`lg(re 1)`/(`h`*`km`)");
    CHECK_EQ(u("0.1 lg(re 2 mW)").str(f), "`0.1 lg(re 2 mW)`");
    CHECK_EQ(u("3 K @ 2").str(f), "`3 K @ 2`");
    CHECK_EQ(u("days since 2000-01-01").str(f), "`days since 2000-01-01`");
    CHECK_EQ(u("1").str(f), "`1`");
    f.one = "-";
    CHECK_EQ(u("1").str(f), "`-`");
    CHECK_EQ(u("0.5").str(f), "0.5");
}
