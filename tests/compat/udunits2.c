/* A program of UDUNITS-2. It must behave in the same way with the library of
 * udu++ and with the original one. With the argument "udupp", it also checks
 * the differences that are documented. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <udunits2.h>

static int checks = 0, failures = 0, messages = 0;
static ut_system* sys;

static void check(int ok, const char* what, int line) {
    ++checks;
    if (!ok) {
        ++failures;
        printf("line %d: %s\n", line, what);
    }
}

static void same(const char* got, const char* expected, int line) {
    ++checks;
    if (!got || strcmp(got, expected) != 0) {
        ++failures;
        printf("line %d: '%s' instead of '%s'\n", line, got ? got : "(null)",
               expected);
    }
}

static int near(double x, double y) {
    return fabs(x - y) <= 1e-12 * fabs(y);
}

#define CHECK(x) check((x) != 0, #x, __LINE__)
#define SAME(got, expected) same(got, expected, __LINE__)

static int count_messages(const char* fmt, va_list args) {
    (void)fmt;
    (void)args;
    return ++messages;
}

static ut_unit* U(const char* text) {
    return ut_parse(sys, text, UT_UTF8);
}

/* Writes and frees the unit */
static const char* text_of(ut_unit* u, unsigned options) {
    static char text[200];
    const int n = u ? ut_format(u, text, sizeof text, options) : -1;
    ut_free(u);
    return n < 0 ? "(null)" : text;
}

static double converted(const char* from, const char* to, double x) {
    ut_unit *a = U(from), *b = U(to);
    cv_converter* c = ut_get_converter(a, b);
    const double y = c ? cv_convert_double(c, x) : NAN;
    cv_free(c);
    ut_free(a);
    ut_free(b);
    return y;
}

static double origin_of(const char* text) {
    return converted(text, "seconds since 1970-01-01", 0);
}

static void test_format(void) {
    static const struct {
        const char *unit, *symbols, *names, *definition, *utf8, *latin1;
    } cases[] = {
        {"m", "m", "meter", "m", "m", "m"},
        {"km/h", "0.277777777777778 m.s-1", "0.277777777777778 meter-second^-1",
         "0.277777777777778 m.s-1", "0.277777777777778 m\u00b7s\u207b\u00b9",
         "0.277777777777778 m/s"},
        {"kg m2/s2", "J", "joule", "m2.kg.s-2", "J", "J"},
        {"W m-2 K-1", "kg.s-3.K-1", "kilogram-second^-3-kelvin^-1",
         "kg.s-3.K-1", "kg\u00b7s\u207b\u00b3\u00b7K\u207b\u00b9",
         "kg/(K\xb7s\xb3)"},
        {"m7", "m7", "meter^7", "m7", "m\u2077", "m7"},
        {"celsius", "K @ 273.15", "degree_Celsius", "K @ 273.15", "\u00b0C",
         "\xb0"
         "C"},
        {"fahrenheit", "0.555555555555556 K @ 459.67",
         "0.555555555555556 kelvin from 459.67", "0.555555555555556 K @ 459.67",
         "0.555555555555556 K @ 459.67", "0.555555555555556 K @ 459.67"},
        {"inch", "0.0254 m", "0.0254 meter", "0.0254 m", "0.0254 m",
         "0.0254 m"},
        {"percent", "0.01 1", "0.01 1", "0.01 1", "0.01 1", "0.01 1"},
        {"", "1", "1", "1", "1", "1"},
        {"dBm", "0.1 lg(re 0.001 W)", "0.1 lg(re 0.001 watt)",
         "0.1 lg(re 0.001 m2.kg.s-3)", "0.1 lg(re 0.001 W)",
         "0.1 lg(re 0.001 W)"},
        {"days since 1970-01-01 12:30:10.25", "d @ 19700101T123010.2500000 UTC",
         "day since 1970-01-01 12:30:10.2500000 UTC",
         "(86400 s) @ 19700101T123010.2500000 UTC",
         "d @ 19700101T123010.2500000 UTC", "d @ 19700101T123010.2500000 UTC"},
    };

    size_t i;
    char small[4];
    ut_unit* u = U("W m-2 K-1");
    for (i = 0; i < sizeof cases / sizeof *cases; ++i) {
        const char* unit = cases[i].unit;
        SAME(text_of(U(unit), UT_ASCII), cases[i].symbols);
        SAME(text_of(U(unit), UT_NAMES), cases[i].names);
        SAME(text_of(U(unit), UT_DEFINITION), cases[i].definition);
        SAME(text_of(U(unit), UT_UTF8), cases[i].utf8);
        SAME(text_of(U(unit), UT_LATIN1), cases[i].latin1);
        SAME(text_of(U(cases[i].symbols), UT_ASCII), cases[i].symbols);
        SAME(text_of(U(cases[i].names), UT_ASCII), cases[i].symbols);
    }
    CHECK(ut_format(u, small, sizeof small, UT_ASCII) == 10);
    SAME(small, "kg.");
    ut_free(u);
}

static void test_parse(void) {
    ut_unit* u = ut_parse(sys, "\xb5m", UT_LATIN1);
    CHECK(u);
    SAME(text_of(u, UT_ASCII), "1e-06 m");
    CHECK(!U("foo") && ut_get_status() == UT_UNKNOWN);
    CHECK(!U("m/"));
    CHECK(!U(" m"));
    CHECK(!U("m "));
    CHECK(!ut_parse(sys, NULL, UT_ASCII) && ut_get_status() == UT_BAD_ARG);
    CHECK(!ut_parse(NULL, "m", UT_ASCII) && ut_get_status() == UT_BAD_ARG);
    SAME(text_of(U("kg-m-s"), UT_ASCII), "m.kg.s");
    SAME(text_of(U("m-second^-1"), UT_ASCII), "m.s-1");
    SAME(text_of(U("K from 273.15"), UT_UTF8), "\u00b0C");
}

static void test_dates(void) {
    static const struct {
        const char* text;
        double seconds;
    } cases[] = {
        {"days since 1970-1-1", 0},
        {"days since 1-1-1 00:00:00", -62135769600},
        {"days since 0-1-1", -62135769600},
        {"days since 0000-01-01", -62135769600},
        {"days since -4712-01-01 12:00:00", -210866760000 + 31622400},
        {"days since 1582-10-04", -12219379200},
        {"days since 1582-10-15", -12219292800},
        {"days since 19700102", 86400},
        {"seconds since 19700101T010203", 3723},
        {"seconds since 19700101T010203.5 UTC", 3723.5},
        {"hours since 1970", 0},
        {"hours since 1970-02", 2678400},
        {"hours since 197002", 2678400},
        {"hours since 1970-01-01 12", 43200},
        {"hours since 1970-01-01 1230", 45000},
        {"hours since 1970-01-01 123045", 45045},
        {"hours since 1970-01-01T06:00:00Z", 21600},
        {"hours since 1970-01-01 06:00 +1:00", 18000},
        {"hours since 1970-01-01 06:00 -03:30", 34200},
        {"hours since 1970-01-01 06:00 +0100", 18000},
        {"hours since 1970-01-01 06:00 -6", 43200},
        {"hours since 1970-01-01 06:00 0:00", 21600},
        {"second after 1970-01-01", 0},
        {"second from 1970-01-01 0:0", 0},
        {"second ref 1970-01-01", 0},
        {"s@19700101", 0},
        {"DAYS SINCE 1970-01-01", 0},
    };

    size_t i;
    int year, month, day, hour, minute;
    double second, resolution;
    for (i = 0; i < sizeof cases / sizeof *cases; ++i) {
        const double x = origin_of(cases[i].text);
        check(x == cases[i].seconds, cases[i].text, __LINE__);
    }
    CHECK(near(
        converted("days since 1900-01-01", "hours since 1970-01-01", 25567.5),
        -12 + 24));
    CHECK(ut_encode_date(2001, 1, 1) == 0);
    CHECK(ut_encode_date(1970, 1, 1) == -978307200);
    CHECK(ut_encode_date(0, 1, 1) == -63114076800);
    CHECK(ut_encode_date(-1, 1, 1) == -63145699200);
    CHECK(ut_encode_date(1970, 2, 30) == -973123200);
    CHECK(ut_encode_clock(1, 2, 3.5) == 3723.5);
    CHECK(ut_encode_clock(24, 0, 0) == 0 && ut_get_status() == UT_BAD_ARG);
    CHECK(ut_encode_time(2001, 1, 2, 1, 0, 1) == 90001);
    ut_decode_time(-978307200 + 3723.5, &year, &month, &day, &hour, &minute,
                   &second, &resolution);
    CHECK(year == 1970 && month == 1 && day == 1);
    CHECK(hour == 1 && minute == 2 && second == 3.5);
    CHECK(resolution > 1e-8 && resolution < 1e-6);
    ut_decode_time(ut_encode_date(1582, 10, 15) - 1, &year, &month, &day, &hour,
                   &minute, &second, &resolution);
    CHECK(year == 1582 && month == 10 && day == 4 && second == 59);
}

static void test_algebra(void) {
    ut_unit *m = U("m"), *s = U("s"), *degree = U("celsius"), *power = U("dBm"),
            *m4 = U("m4"), *one = ut_get_dimensionless_unit_one(sys);
    SAME(text_of(ut_multiply(m, s), 0), "m.s");
    SAME(text_of(ut_multiply(degree, m), 0), "m.K");
    SAME(text_of(ut_divide(m, s), 0), "m.s-1");
    SAME(text_of(ut_invert(s), 0), "Hz");
    SAME(text_of(ut_raise(m, 3), 0), "m3");
    SAME(text_of(ut_raise(m, 0), 0), "1");
    SAME(text_of(ut_root(m4, 2), 0), "m2");
    SAME(text_of(ut_scale(1000, m), 0), "1000 m");
    SAME(text_of(ut_scale(2, degree), 0), "2 K @ 136.575");
    SAME(text_of(ut_offset(degree, 5), 0), "K @ 278.15");
    SAME(text_of(ut_offset(s, 5), 0), "s @ 5");
    SAME(text_of(ut_log(10, m), 0), "lg(re 1 m)");
    SAME(text_of(ut_log(2, m), 0), "lb(re 1 m)");
    SAME(text_of(ut_offset_by_time(s, 0), 0),
         "s @ 20010101T000000.000000000 UTC");
    SAME(text_of(ut_multiply(power, one), 0), "0.1 lg(re 0.001 W)");
    SAME(text_of(ut_clone(m), 0), "m");

    CHECK(!ut_root(m, 2) && ut_get_status() == UT_MEANINGLESS);
    CHECK(!ut_raise(m, 256) && ut_get_status() == UT_BAD_ARG);
    CHECK(!ut_root(m, 0) && ut_get_status() == UT_BAD_ARG);
    CHECK(!ut_scale(0, m) && ut_get_status() == UT_BAD_ARG);
    CHECK(!ut_log(1, m) && ut_get_status() == UT_BAD_ARG);
    CHECK(!ut_raise(power, 2) && ut_get_status() == UT_MEANINGLESS);
    CHECK(!ut_offset_by_time(m, 0));
    CHECK(!ut_clone(NULL) && ut_get_status() == UT_BAD_ARG);
    CHECK(ut_get_system(m) == sys && ut_get_status() == UT_SUCCESS);
    ut_free(m);
    ut_free(m4);
    ut_free(s);
    ut_free(degree);
    ut_free(power);
    ut_free(one);
    ut_free(NULL);
}

static void test_comparison(void) {
    ut_unit *m = U("m"), *inch = U("inch"), *s = U("s"), *hz = U("Hz"),
            *rad = U("rad"), *day = U("day"), *date = U("s since 1970-01-01"),
            *other;
    ut_system* second = ut_read_xml(NULL);
    CHECK(second);
    other = ut_parse(second, "m", UT_ASCII);
    CHECK(ut_are_convertible(m, inch) && !ut_are_convertible(m, s));
    CHECK(ut_are_convertible(s, hz) && !ut_are_convertible(s, date));
    CHECK(!ut_are_convertible(m, NULL) && ut_get_status() == UT_BAD_ARG);
    CHECK(ut_same_system(m, s) && !ut_same_system(m, other));
    CHECK(!ut_get_converter(m, other));
    CHECK(ut_get_status() == UT_NOT_SAME_SYSTEM);
    CHECK(!ut_get_converter(m, s) && ut_get_status() == UT_MEANINGLESS);
    CHECK(ut_compare(m, m) == 0 && ut_compare(m, s) != 0);
    CHECK(ut_compare(m, s) * ut_compare(s, m) < 0);
    CHECK(ut_compare(NULL, NULL) == 0 && ut_compare(NULL, m) < 0);
    CHECK(ut_is_dimensionless(rad) && !ut_is_dimensionless(day));
    SAME(ut_get_name(hz, UT_ASCII), "hertz");
    SAME(ut_get_symbol(day, UT_ASCII), "d");
    CHECK(!ut_get_name(inch, UT_ASCII) && !ut_get_symbol(inch, UT_ASCII));
    ut_free(m);
    ut_free(inch);
    ut_free(s);
    ut_free(hz);
    ut_free(rad);
    ut_free(day);
    ut_free(date);
    ut_free(other);
    ut_free_system(second);

    SAME(text_of(ut_get_unit_by_name(sys, "Meters"), 0), "m");
    SAME(text_of(ut_get_unit_by_symbol(sys, "Pa"), 0), "Pa");
    CHECK(!ut_get_unit_by_name(sys, "kilometer"));
    CHECK(ut_get_status() == UT_SUCCESS);
    CHECK(!ut_get_unit_by_symbol(sys, "km"));
    CHECK(!ut_get_unit_by_symbol(sys, "meter"));
}

static void test_converters(void) {
    /* From the origin of ut_encode_time() */
    CHECK(near(converted("days since 2001-01-02", "s", 1), 172800));
    CHECK(near(converted("s", "days since 2001-01-02", 172800), 1));
    double x[] = {1, 2, 3, 4, 5}, y[3];
    const float f[] = {0, 100};
    float g[2];
    char text[100];
    ut_unit *a = U("celsius"), *b = U("fahrenheit");
    cv_converter *c = ut_get_converter(a, b), *d, *e;
    ut_free(a);
    ut_free(b);
    CHECK(cv_convert_floats(c, f, 2, g) == g);
    CHECK(fabs(g[0] - 32) < 1e-4 && fabs(g[1] - 212) < 1e-4);
    CHECK(near(cv_convert_double(c, 100), 212));
    cv_free(c);
    CHECK(near(converted("dBm", "W", 30), 1));
    CHECK(near(converted("W", "dBm", 1), 30));
    CHECK(near(converted("s", "kHz", 2), 0.0005));

    c = cv_get_scale(2);
    CHECK(cv_convert_doubles(c, x, 3, y) == y && y[2] == 6);
    CHECK(cv_convert_doubles(c, x, 4, x + 1) == x + 1); /* overlapping */
    CHECK(x[0] == 1 && x[1] == 2 && x[2] == 4 && x[3] == 6 && x[4] == 8);
    CHECK(cv_convert_doubles(c, x + 1, 4, x) == x);
    CHECK(x[0] == 4 && x[1] == 8 && x[2] == 12 && x[3] == 16);
    d = cv_get_offset(3);
    e = cv_combine(c, d);
    cv_free(c);
    cv_free(d);
    CHECK(cv_convert_double(e, 5) == 13);
    CHECK(cv_get_expression(e, text, sizeof text, "x") == 7);
    SAME(text, "2*x + 3");
    CHECK(cv_get_expression(e, text, 4, "a b") == 11);
    SAME(text, "2*(");
    cv_get_expression(e, text, sizeof text, "(x/(m/s))");
    SAME(text, "2*(x/(m/s)) + 3");
    cv_free(e);
    c = cv_get_log(10);
    CHECK(near(cv_convert_double(c, 1000), 3));
    cv_get_expression(c, text, sizeof text, "x");
    SAME(text, "lg(x)");
    cv_free(c);
    c = cv_get_pow(2);
    CHECK(cv_convert_double(c, 5) == 32);
    cv_free(c);
    c = cv_get_inverse();
    CHECK(cv_convert_double(c, 4) == 0.25);
    cv_free(c);
    c = cv_get_trivial();
    CHECK(cv_convert_float(c, 4) == 4);
    cv_free(c);
    CHECK(!cv_get_log(1) && !cv_combine(NULL, NULL));
    cv_free(NULL);
}

static char visited[200];

static ut_status basic(const ut_unit* u, void* arg) {
    (void)arg;
    strcat(visited, ut_get_symbol(u, UT_ASCII));
    return UT_SUCCESS;
}

static ut_status product(const ut_unit* u, int count,
                         const ut_unit* const* units, const int* powers,
                         void* arg) {
    int i;
    (void)u;
    for (i = 0; i < count; ++i) {
        basic(units[i], arg);
        sprintf(visited + strlen(visited), "%d", powers[i]);
    }
    return UT_SUCCESS;
}

static ut_status galilean(const ut_unit* u, double scale, const ut_unit* below,
                          double offset, void* arg) {
    (void)u;
    sprintf(visited + strlen(visited), "%g[", scale);
    ut_accept_visitor(below, (const ut_visitor*)arg, arg);
    sprintf(visited + strlen(visited), "]%g", offset);
    return UT_SUCCESS;
}

static ut_status timestamp(const ut_unit* u, const ut_unit* below,
                           double origin, void* arg) {
    (void)u;
    (void)below;
    (void)arg;
    sprintf(visited + strlen(visited), "@%.0f", origin);
    return UT_VISIT_ERROR;
}

static ut_status logarithm(const ut_unit* u, double base, const ut_unit* below,
                           void* arg) {
    (void)u;
    sprintf(visited + strlen(visited), "log%g(", base);
    ut_accept_visitor(below, (const ut_visitor*)arg, arg);
    strcat(visited, ")");
    return UT_SUCCESS;
}

static const char* visit(const char* text, ut_status expected) {
    ut_visitor v;
    ut_unit* u = U(text);
    v.visit_basic = basic;
    v.visit_product = product;
    v.visit_galilean = galilean;
    v.visit_timestamp = timestamp;
    v.visit_logarithmic = logarithm;
    visited[0] = '\0';
    CHECK(ut_accept_visitor(u, &v, &v) == expected);
    ut_free(u);
    return visited;
}

static void test_visitors(void) {
    SAME(visit("m", UT_SUCCESS), "m");
    SAME(visit("N", UT_SUCCESS), "m1kg1s-2");
    SAME(visit("0.5 m/s", UT_SUCCESS), "0.5[m1s-1]0");
    SAME(visit("dBm", UT_SUCCESS), "0.1[log10(0.001[m2kg1s-3]0)]0");
    SAME(visit("s since 2001-01-02", UT_VISIT_ERROR), "@86400");
}

static void test_errors(void) {
    ut_status status;
    char text[] = "a b ";
    ut_error_message_handler previous;
    messages = 0;
    CHECK(!ut_scale(0, NULL) && messages == 1);
    previous = ut_set_error_message_handler(ut_ignore);
    CHECK(previous == count_messages);
    CHECK(!ut_scale(0, NULL) && messages == 1);
    CHECK(ut_set_error_message_handler(previous) == ut_ignore);
    ut_set_status(UT_PARSE);
    CHECK(ut_get_status() == UT_PARSE);
    SAME(ut_trim(text, UT_LATIN1), "a b");
    CHECK(!ut_read_xml("/does/not/exist.xml"));
    SAME(ut_get_path_xml("here.xml", &status), "here.xml");
    CHECK(status == UT_OPEN_ARG);
    CHECK(ut_get_path_xml(NULL, &status));
}

static void test_differences(void) {
    ut_unit* second = U("s");
    char text[] = " \t m \n";
    SAME(ut_trim(text, UT_ASCII), "m"); /* the original gives "m \n" */
    CHECK(!U("m/") && ut_get_status() == UT_SYNTAX);
    /* Not units */
    CHECK(!U("m2.5") && !U("m -2") && !U("m+2") && !U("2-3"));
    /* Dates that do not exist */
    CHECK(!U("days since 1970-02-30") && !U("days since 1582-10-10"));
    CHECK(!U("days since 1970-13-01") && !U("days since -4-2-29"));
    CHECK(origin_of("days since -5-2-29") < origin_of("days since -5-3-1"));
    /* All the texts written can be read */
    SAME(text_of(U("s\u207b\u00b9"), 0), "Hz");
    /* More units */
    CHECK(near(converted("dB", "1", 10), 10));
    /* Without meaning */
    CHECK(!U("m^0.5") && !U("dB/m"));
    /* The original takes the scale of the minute as an origin */
    CHECK(near(converted("s since 2001-01-02", "min", 60), 1441));
    /* Numbers that are not finite */
    CHECK(!ut_scale(INFINITY, second) && !ut_scale(NAN, second));
    CHECK(!ut_offset(second, INFINITY) && !ut_offset(second, NAN));
    CHECK(!ut_offset_by_time(second, NAN) && !ut_log(NAN, second));
    ut_free(second);
    CHECK(!U("m^256") && !U("m^200.m^100"));
}

/* Units defined by the program, in a system with a database */
static void test_definitions(void) {
    ut_system* own = ut_read_xml(NULL);
    ut_unit *apple = ut_new_base_unit(own),
            *metre = ut_get_unit_by_name(own, "meter");
    ut_unit *box, *u, *v;
    char text[100];
    CHECK(apple && metre && ut_same_system(apple, metre));
    CHECK(ut_format(apple, text, sizeof text, UT_ASCII) == -1);
    CHECK(ut_map_name_to_unit("Apple", UT_ASCII, apple) == UT_SUCCESS);
    CHECK(ut_map_symbol_to_unit("ap", UT_ASCII, apple) == UT_SUCCESS);
    CHECK(ut_map_unit_to_symbol(apple, "ap", UT_ASCII) == UT_SUCCESS);
    CHECK(ut_map_unit_to_name(apple, "apple", UT_ASCII) == UT_SUCCESS);
    box = ut_scale(12, apple);
    CHECK(ut_map_name_to_unit("box", UT_ASCII, box) == UT_SUCCESS);
    CHECK(ut_map_name_to_unit("box", UT_ASCII, apple) == UT_EXISTS);
    /* With prefixes, powers, any case for names, and units of the database */
    u = ut_parse(own, "kiloBOX2/m2", UT_ASCII);
    CHECK(u && ut_format(u, text, sizeof text, UT_ASCII) > 0);
    SAME(text, "144000000 m-2.ap2");
    ut_free(u);
    u = ut_parse(own, "kap", UT_ASCII);
    v = ut_parse(own, "boxes", UT_ASCII);
    CHECK(u && !v && !ut_parse(own, "kAP", UT_ASCII));
    CHECK(ut_format(u, text, sizeof text, UT_NAMES) > 0);
    SAME(text, "1000 apple");
    CHECK(!ut_are_convertible(u, metre));
    ut_free(u);
    CHECK(ut_map_symbol_to_unit("ap1", UT_ASCII, box) == UT_SUCCESS);
    u = ut_parse(own, "ap1", UT_ASCII);
    CHECK(u && ut_compare(u, apple) == 0);
    ut_free(u);
    /* Several prefixes, but only one symbol */
    CHECK(!ut_parse(own, "zzm", UT_ASCII));
    u = ut_parse(own, "kilokiloap", UT_ASCII);
    CHECK(u && ut_format(u, text, sizeof text, UT_ASCII) > 0);
    SAME(text, "1000000 ap");
    ut_free(u);
    /* Units of the database can be removed, and defined again */
    CHECK(ut_map_symbol_to_unit("yd", UT_ASCII, box) == UT_SUCCESS ||
          ut_get_status() == UT_EXISTS);
    u = ut_parse(own, "km", UT_ASCII);
    CHECK(u && ut_are_convertible(u, metre));
    ut_free(u);
    CHECK(ut_unmap_symbol_to_unit(own, "m", UT_ASCII) == UT_SUCCESS);
    CHECK(!ut_get_unit_by_symbol(own, "m") && !ut_parse(own, "m", UT_ASCII));
    CHECK(ut_map_symbol_to_unit("m", UT_ASCII, apple) == UT_SUCCESS);
    u = ut_parse(own, "m", UT_ASCII);
    CHECK(u && ut_compare(u, apple) == 0);
    ut_free(u);
    CHECK(ut_unmap_unit_to_symbol(metre, UT_ASCII) == UT_SUCCESS);
    CHECK(ut_map_unit_to_symbol(metre, "mt", UT_ASCII) == UT_SUCCESS);
    SAME(ut_get_symbol(metre, UT_ASCII), "mt");
    CHECK(ut_add_symbol_prefix(own, "k", 1000) == UT_SUCCESS);
    CHECK(ut_add_symbol_prefix(own, "k", 1024) == UT_EXISTS);
    CHECK(ut_add_symbol_prefix(own, "Ki", 1024) == UT_SUCCESS);
    u = ut_parse(own, "km", UT_ASCII);
    CHECK(u && ut_are_convertible(u, apple));
    ut_free(u);
    /* The other system is the same */
    u = U("m");
    CHECK(ut_compare(u, metre) != 0);
    CHECK(ut_compare(u, metre) == -ut_compare(metre, u));
    ut_free(u);
    CHECK(near(converted("m", "cm", 1), 100));
    ut_free(apple);
    ut_free(metre);
    ut_free(box);
    ut_free_system(own);
}

int main(int argc, char** argv) {
    ut_set_error_message_handler(count_messages);
    sys = ut_read_xml(NULL);
    if (!sys)
        return 1;
    test_format();
    test_parse();
    test_dates();
    test_algebra();
    test_comparison();
    test_converters();
    test_visitors();
    test_errors();
    test_definitions();
    if (argc > 1 && strcmp(argv[1], "udupp") == 0)
        test_differences();
    ut_free_system(sys);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
