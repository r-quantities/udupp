// Times as numbers: seconds since 2001-01-01 in the mixed calendar, which is
// Julian until 1582-10-04 and Gregorian from 1582-10-15.
#include "compat.hpp"

#include <cfloat>
#include <cmath>
#include <cstdlib>

namespace {

constexpr double day_length = 86400;

std::int64_t floor_div(std::int64_t a, std::int64_t b) {
    return a / b - (a % b < 0);
}

/// Days from 0000-03-01 of the same calendar to a date. Months and days out of
/// range count from the previous ones.
std::int64_t days_of(std::int64_t year, int month, int day, bool gregorian) {
    // Years start in March, so that leap days are the last ones
    const std::int64_t months = year * 12 + month - 3;
    const std::int64_t y = floor_div(months, 12), m = months - y * 12;
    std::int64_t days = y * 365 + floor_div(y, 4) + (m * 153 + 2) / 5 + day - 1;
    if (gregorian)
        days += floor_div(y, 400) - floor_div(y, 100);
    return days;
}

/// From 0000-03-01 to 2001-01-01, in days of each calendar. In the Julian one,
/// 2001-01-01 is 2000-12-19.
const std::int64_t gregorian_zero = days_of(2001, 1, 1, true);
const std::int64_t julian_zero = days_of(2000, 12, 19, false);
const std::int64_t reform = days_of(1582, 10, 15, true) - gregorian_zero;

struct Date {
    int year, month, day;
};

Date date_of(std::int64_t days) {
    const bool gregorian = days >= reform;
    days += gregorian ? gregorian_zero : julian_zero;
    // A year that is not later, and then forwards
    std::int64_t y = floor_div(days * 400, 146100) - 1;
    auto start = [&](std::int64_t year) {
        return days_of(year, 3, 1, gregorian);
    };
    while (start(y + 1) <= days)
        ++y;
    const auto rest = static_cast<int>(days - start(y));
    const int m = (rest * 5 + 2) / 153;
    const int day = rest - (m * 153 + 2) / 5 + 1;
    std::int64_t year = y + (m >= 10);
    if (year <= 0)
        --year;  // there is no year 0
    return {static_cast<int>(year), m < 10 ? m + 3 : m - 9, day};
}

}  // namespace

double ut_encode_date(int year, int month, int day) {
    const std::int64_t y = year == 0 ? 1 : year < 0 ? year + 1 : year;
    std::int64_t days = days_of(y, month, day, true) - gregorian_zero;
    if (std::make_tuple(year, month, day) < std::make_tuple(1582, 10, 15))
        days = days_of(y, month, day, false) - julian_zero;
    return static_cast<double>(days) * day_length;
}

double ut_encode_clock(int hours, int minutes, double seconds) {
    compat::set(UT_SUCCESS);
    if (std::abs(hours) >= 24 || std::abs(minutes) >= 60 ||
        !(std::fabs(seconds) <= 62)) {
        compat::set(UT_BAD_ARG);
        return 0;
    }
    return hours * 3600. + minutes * 60. + seconds;
}

double ut_encode_time(int year, int month, int day, int hour, int minute,
                      double second) {
    return ut_encode_date(year, month, day) +
           ut_encode_clock(hour, minute, second);
}

void ut_decode_time(double value, int* year, int* month, int* day, int* hour,
                    int* minute, double* second, double* resolution) {
    const double error = std::ldexp(std::fabs(value), -DBL_MANT_DIG);
    double days = std::floor(value / day_length);
    double rest = value - days * day_length;
    // An integer number of seconds, if it can be one
    if (const double whole = std::round(rest); std::fabs(rest - whole) <= error)
        rest = whole;
    if (rest >= day_length) {
        rest -= day_length;
        ++days;
    }
    const Date date = date_of(static_cast<std::int64_t>(days));
    const int minutes = static_cast<int>(rest / 60);
    *year = date.year;
    *month = date.month;
    *day = date.day;
    *hour = minutes / 60;
    *minute = minutes % 60;
    *second = rest - minutes * 60.;
    *resolution = error;
}
