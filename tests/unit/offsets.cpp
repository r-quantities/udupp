#include "check.hpp"

using namespace test;

TEST("Points and differences") {
    CHECK(u("degC").kind() == udu::Kind::offset);
    CHECK(u("W/degC").kind() == udu::Kind::linear);
    CHECK_EQ(u("degC").difference().str(), "delta_degC");
    CHECK(u("delta_degC") == u("K"));
    CHECK(u("degC").difference() == u("K") && u("degF").difference() != u("K"));
    CHECK(same_expression(u("K").difference(), u("K")));
    CHECK(u("W/degC") == u("W/K"));
    CHECK_EQ((u("W/degC") * u("degC")).str(), "W");
    CHECK_EQ((u("W/degC") / u("W") * u("degC") * u("degC")).str(),
             "delta_degC");
}

TEST("Conversion") {
    CHECK_EQ(converter(u("mdegC"), u("degC"))(25000), 25.0);
    CHECK_EQ(converter(u("degF"), u("degC"))(212), 100.0);
    CHECK_EQ(converter(u("degF"), u("degC"))(-40), -40.0);
    CHECK_EQ(converter(u("degC"), u("degF"))(37), 98.6);
    CHECK_EQ(converter(u("degC"), u("K"))(20), 293.15);
    CHECK_EQ(converter(u("delta_degF"), u("K"))(9), 5.0);
    CHECK_EQ(converter(u("degC @ 5"), u("K"))(0), 278.15);
}

TEST("Wrong uses") {
    const udu::System& sys = shared();
    CHECK_EQ(outcome(sys.try_parse("delta_m")), "unknown_identifier");
    CHECK_EQ(outcome(sys.try_parse("s @ 5")), "syntax");
}
