#include "check.hpp"

#include <cstdio>

using namespace test;

namespace {

const udu::Unit& epoch() {
    static const udu::Unit unit = u("s since 1970-01-01");
    return unit;
}

/// Since the epoch, or NAN if the date is wrong.
double seconds(const std::string& date) {
    auto r = shared().try_parse("s since " + date);
    return r ? converter(*r, epoch())(0) : NAN;
}

}  // namespace

TEST("Instants") {
    CHECK_EQ(seconds("2000-01-01"), 946684800.0);
    CHECK_EQ(seconds("1969-12-31 23:59:59.5"), -0.5);
    CHECK_EQ(seconds("1970-01-01 12:00 +05:30"), 6.5 * 3600);
    CHECK_EQ(seconds("1970-01-01T12:00-0530"), 17.5 * 3600);
    CHECK_EQ(seconds("1970-01-01 -5"), 5 * 3600.0);
    CHECK_EQ(seconds("1970-01-01 UTC"), 0.0);
    CHECK_EQ(seconds("1972-06-30 23:59:60"), seconds("1972-07-01"));
    CHECK_EQ(seconds("1972-07-01 05:29:60+05:30"), seconds("1972-07-01"));
    CHECK_EQ(seconds("1582-10-15") - seconds("1582-10-04"), 86400.0);
    // Julian day 0.5 is -4712-01-01; these are at midnight
    CHECK_EQ(seconds("0001-01-01") / 86400, 1721423.5 - 2440587.5);
    CHECK_EQ(seconds("1500-02-29") / 86400, -171596.0);  // 1500-03-10 Gregorian
}

TEST("Calendars") {
    const udu::System& sys = shared();
    auto proleptic = [&](const char* s) {
        return sys.try_parse(s, {udu::Calendar::proleptic_gregorian});
    };
    CHECK_EQ(proleptic("days since 1582-10-14")->str(),
             "days since 1582-10-04");
    CHECK(*proleptic("days since 1582-10-15") == u("days since 1582-10-15"));
    CHECK_EQ(outcome(proleptic("days since 1500-02-29")), "invalid_date");
    CHECK_EQ(outcome(sys.try_parse("days since 1582-10-14")), "invalid_date");
}

TEST("Wrong dates") {
    for (const char* bad : {"1970-02-29",
                            "1900-02-29",
                            "1970-00-01",
                            "1970-13-01",
                            "1970-04-31",
                            "0000-01-01",
                            "70-01-01",
                            "1970-01",
                            "1970-001-01",
                            "1970-01-011",
                            "1970-01-01 24:00",
                            "1970-01-01 12:60",
                            "1970-01-01 12:00:61",
                            "1970-01-01 12:30:60",
                            "1970-01-01 +15",
                            "1970-01-01 +05:",
                            "1970-01-01T",
                            "1970-01-01-5",
                            "0001-01-01 +5",
                            "9999999-01-01",
                            ""})
        CHECK(std::isnan(seconds(bad)));
}

TEST("Every day of eight centuries") {
    const udu::System& sys = shared();
    // Each one comes back, and is one day after the last.
    double last = seconds("1399-12-31");
    int wrong = 0;
    for (int y = 1400; y < 2200; ++y)
        for (int m = 1; m <= 12; ++m)
            for (int d = 1; d <= 31; ++d) {
                char text[40];
                std::snprintf(text, sizeof text, "s since %04d-%02d-%02d", y, m,
                              d);
                auto r = sys.try_parse(text);
                if (!r)
                    continue;
                const double t = converter(*r, epoch())(0);
                wrong += t - last != 86400 || r->str() != text;
                last = t;
            }
    CHECK_EQ(wrong, 0);
    CHECK_EQ(last, seconds("2199-12-31"));
}

TEST("Units with an origin") {
    const udu::Unit days = u("days since 2000-01-01 06:00 +6");
    CHECK_EQ(days.str(), "days since 2000-01-01");
    CHECK_EQ(days.origin(), "2000-01-01");
    CHECK(days.kind() == udu::Kind::time);
    CHECK(days == u("24 h since 2000-01-01") && days != u("days"));
    CHECK_EQ(days.difference().str(), "days");
    CHECK_EQ(days.base().str(), "s since 1970-01-01");
    CHECK_EQ(converter(days, u("hours since 2000-01-02"))(1.5), 12.0);
    CHECK_EQ(outcome(try_converter(days, u("s"))), "not_convertible");
    CHECK(relation(days, u("s")) == udu::Relation::incompatible);
    CHECK_EQ((days * u("m")).str(), "days m");
}

TEST("Text") {
    const udu::System& sys = shared();
    for (const char* text :
         {"s since 1970-01-01 12:30", "s since 1970-01-01 00:00:01",
          "2 h since 0001-01-01 23:59:59.000001",
          "s since 1969-12-31 23:59:59.9", "m s/km since 12345-01-01"}) {
        CHECK_EQ(u(text).str(), text);
        CHECK(same_expression(sys.parse(u(text).str()), u(text)));
    }
}

TEST("Errors") {
    const udu::System& sys = shared();
    CHECK_EQ(outcome(sys.try_parse("(days since 2000-01-01) 2")), "syntax");
    CHECK_EQ(outcome(sys.try_parse("Hz since 2000-01-01")), "syntax");
    CHECK_EQ(
        outcome(sys.try_parse("s since 2000-01-01 00:00:00.1234567890123")),
        "overflow");
    auto r = sys.try_parse("days since 1970-02-30 12:00");
    CHECK(!r && r.error().position == 11 && r.error().length == 10);
}

TEST("A definition with its own origin") {
    udu::System other;
    udu::Definition mjd;
    mjd.symbols = {"MJD"};
    mjd.def = "days since 1858-11-17";
    CHECK_EQ(outcome(other.try_install(mjd)), "ok");
    CHECK_EQ(
        converter(other.parse("MJD"), other.parse("s since 1970-01-01"))(40587),
        0.0);
    CHECK_EQ(converter(other.parse("kMJD"), other.parse("MJD"))(1), 1000.0);
    CHECK_EQ(other.parse("MJD").difference().str(), "delta_MJD");
    CHECK_EQ(other.parse("m/MJD").str(), "m/MJD");
    CHECK_EQ(outcome(other.try_parse("MJD since 2000-01-01")), "syntax");
}
