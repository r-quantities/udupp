// Units and their algebra.
#include "compat.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace udu::detail;
using compat::get;
using compat::guard;
using compat::node;
using compat::Shape;

namespace {

/// Reports the arguments that are NULL.
template <class... T>
bool given(const char* function, const T*... arguments) {
    if ((... && arguments))
        return true;
    compat::fail(UT_BAD_ARG, std::string(function) + "(): NULL argument");
    return false;
}

/// Exponents are integers, and logarithms of ratios are alone.
bool representable(const Canon& c) {
    for (const Power& p : c.dimension)
        if (p.exp.den != 1 ||
            (p.base == ratio_base &&
             (c.dimension.size() > 1 || p.exp != udu::Rational(1))))
            return false;
    return true;
}

ut_unit* copy(const ut_unit* u) {
    return reinterpret_cast<ut_unit*>(new compat::Handle(get(u)));
}

bool is_one(const ut_unit* u) {
    const Expression& e = node(u).expression;
    return e.factors.empty() && e.coefficient.is_one() && !e.is_point();
}

/// Whether both units are given and of the same system.
bool together(const char* function, const ut_unit* a, const ut_unit* b) {
    if (!given(function, a, b))
        return false;
    if (get(a).system == get(b).system)
        return true;
    compat::fail(UT_NOT_SAME_SYSTEM,
                 std::string(function) + "(): Units in different unit-systems");
    return false;
}

/// The error of an operation that udu++ does not have for a unit.
ut_unit* meaningless(const char* function, const std::string& why) {
    compat::fail(UT_MEANINGLESS, std::string(function) + "(): " + why);
    return nullptr;
}

/// As in the names that udunits2 writes, a no-break space is a letter.
std::string with_underscores(std::string s) {
    for (std::size_t i = 0; (i = s.find("\u00a0", i)) != s.npos;)
        s.replace(i, 2, "_");
    return s;
}

/// Characters that no unit has are unknown, instead of a wrong syntax.
ut_status status_of(const udu::Error& e, const std::string& text) {
    if (e.code == udu::Errc::unknown_identifier ||
        (e.code == udu::Errc::syntax && e.position < text.size() &&
         std::strchr("!#$&,:;<=>?[\\]`{|}~", text[e.position])))
        return UT_UNKNOWN;
    return UT_SYNTAX;
}

bool is_time(const ut_unit* u) {
    const Canon& c = *node(u).canon;
    return c.type == Canon::Type::plain && get(u).system->impl->is_time(c);
}

std::optional<Fraction> fraction(double x) {
    if (x == 0)
        return Fraction{};
    if (!std::isfinite(x))
        return std::nullopt;
    return to_fraction(compat::decimal(std::fabs(x)), x < 0);
}

/// The order of udunits2: products, units with a scale or an offset, logarithms
/// and times.
int compare(const Shape& a, const Shape& b) {
    auto kind = [](const Shape& s) {
        return s.type == Shape::Type::time     ? 3
               : s.scale != 1 || s.offset != 0 ? 1
               : s.type == Shape::Type::level  ? 2
                                               : 0;
    };
    auto order = [](auto x, auto y) {
        return x < y ? -1 : y < x ? 1 : 0;
    };
    auto products = [&](const PowerList& x, const PowerList& y) {
        int c = order(x.size(), y.size());
        for (std::size_t i = 0; c == 0 && i < x.size(); ++i) {
            const Power &p = x.begin()[i], &q = y.begin()[i];
            c = order(p.base, q.base);
            if (c == 0)
                c = order(p.exp.num, q.exp.num);
        }
        return c;
    };
    for (int c : {order(kind(a), kind(b)), order(a.origin, b.origin),
                  order(a.offset, b.offset), order(a.scale, b.scale),
                  order(a.type, b.type), products(a.product, b.product),
                  order(to_double(a.reference), to_double(b.reference)),
                  order(a.base, b.base)})
        if (c != 0)
            return c;
    return 0;
}

/// In products, times are only their unit.
udu::Unit factor(const ut_unit* u) {
    const Node& n = node(u);
    return n.expression.dated ? Access::unit(n.difference) : get(u).unit;
}

bool is_level(const ut_unit* u) {
    const Canon& c = *node(u).canon;
    return c.type == Canon::Type::level || c.ratio;
}

ut_unit* power(const char* function, const ut_unit* u, udu::Rational k) {
    return compat::wrap(function, get(u).system, try_pow(factor(u), k));
}

}  // namespace

Decimal compat::decimal(double x) {
    char text[40];
    for (int digits = 15; digits <= 17; ++digits) {
        std::snprintf(text, sizeof text, "%.*g", digits, x);
        if (std::strtod(text, nullptr) == x)
            break;
    }
    std::replace(text, text + sizeof text, ',', '.');  // locales
    return read_decimal(text);
}

ut_unit* compat::wrap(const char* function, ut_system* system,
                      const udu::Result<udu::Unit>& u) {
    if (!u) {
        fail(function, u.error());
        return nullptr;
    }
    if (!representable(*Access::node(*u)->canon))
        return meaningless(function,
                           "udunits2 has no units like '" + u->str() + "'");
    return reinterpret_cast<ut_unit*>(new Handle{*u, system});
}

udu::Result<udu::Unit> compat::intern(ut_system* system, Expression e) {
    auto n = system->impl->intern(std::move(e));
    if (!n)
        return n.error();
    return Access::unit(*n);
}

udu::Result<udu::Unit> compat::build(ut_system* system,
                                     const PowerList& product,
                                     const Magnitude& magnitude,
                                     Fraction offset) {
    udu::Unit out = system->system.parse("1");
    for (const Power& p : product) {
        Expression e;
        e.factors.push_back({system->impl->base(p.base).symbol, 1});
        out = out * pow(intern(system, std::move(e)).value(), p.exp);
    }
    Expression e = Access::node(out)->expression;
    e.coefficient = magnitude;
    e.shift = offset;
    return intern(system, std::move(e));
}

ut_system* ut_get_system(const ut_unit* u) {
    compat::set(UT_SUCCESS);
    return given("ut_get_system", u) ? get(u).system : nullptr;
}

ut_unit* ut_get_dimensionless_unit_one(const ut_system* s) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_get_dimensionless_unit_one", s))
            return nullptr;
        return compat::wrap("ut_get_dimensionless_unit_one",
                            const_cast<ut_system*>(s), s->system.parse("1"));
    });
}

ut_unit* ut_clone(const ut_unit* u) {
    return guard<ut_unit*>(
        nullptr, [&] { return given("ut_clone", u) ? copy(u) : nullptr; });
}

void ut_free(ut_unit* u) {
    delete reinterpret_cast<compat::Handle*>(u);
}

int ut_is_dimensionless(const ut_unit* u) {
    compat::set(UT_SUCCESS);
    if (!given("ut_is_dimensionless", u))
        return 0;
    const Canon& c = *node(u).canon;
    if (c.type == Canon::Type::level || c.ratio)
        return compat::shape_of(c).scale == 1;  // as udunits2
    return c.type == Canon::Type::plain && c.reduced.empty();
}

int ut_same_system(const ut_unit* a, const ut_unit* b) {
    compat::set(UT_SUCCESS);
    return given("ut_same_system", a, b) && get(a).system == get(b).system;
}

int ut_compare(const ut_unit* a, const ut_unit* b) {
    return guard(0, [&] {
        if (!a || !b)
            return (a ? 1 : 0) - (b ? 1 : 0);
        if (get(a).system != get(b).system)
            return std::less<>()(get(a).system, get(b).system) ? -1 : 1;
        const Canon *x = node(a).canon, *y = node(b).canon;
        return x == y ? 0 : compare(compat::shape_of(*x), compat::shape_of(*y));
    });
}

int ut_are_convertible(const ut_unit* a, const ut_unit* b) {
    return guard(0, [&] {
        return together("ut_are_convertible", a, b) &&
                       relation(get(a).unit, get(b).unit) !=
                           udu::Relation::incompatible
                   ? 1
                   : 0;
    });
}

cv_converter* ut_get_converter(ut_unit* from, ut_unit* to) {
    return guard<cv_converter*>(nullptr, [&]() -> cv_converter* {
        if (!together("ut_get_converter", from, to))
            return nullptr;
        udu::ConvertOptions options;
        options.allow_reciprocal = true;
        udu::Unit a = get(from).unit, b = get(to).unit;
        // Without an origin, times start at that of ut_encode_time()
        const bool dated = node(from).expression.dated;
        if (dated != node(to).expression.dated && is_time(dated ? to : from)) {
            ut_unit* other = ut_offset_by_time(dated ? to : from, 0);
            if (!other)
                return nullptr;
            (dated ? b : a) = get(other).unit;
            ut_free(other);
        }
        auto c = try_converter(a, b, options);
        if (!c) {
            if (c.error().code == udu::Errc::not_convertible)
                // The text that programs know
                compat::fail(UT_MEANINGLESS,
                             "ut_get_converter(): Units not convertible: '" +
                                 a.str() + "' and '" + b.str() + "'");
            else
                compat::fail("ut_get_converter", c.error());
            return nullptr;
        }
        return compat::wrap(*c);
    });
}

ut_unit* ut_scale(double factor, const ut_unit* u) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_scale", u))
            return nullptr;
        if (factor == 0 || !std::isfinite(factor)) {
            compat::fail(UT_BAD_ARG, "ut_scale(): Invalid factor argument");
            return nullptr;
        }
        if (factor == 1)
            return copy(u);
        Expression e = node(u).expression;
        if (e.dated)
            return meaningless("ut_scale", "Times cannot be scaled");
        Magnitude m = from_decimal(compat::decimal(std::fabs(factor)));
        m.negative = factor < 0;
        const Canon& c = *node(u).canon;
        const bool plain = c.type == Canon::Type::plain && c.offset.num != 0;
        auto scale = combine(plain ? c.magnitude : e.coefficient, m);
        // The zero does not move
        auto inverse = to_fraction(*combine(Magnitude{}, m, -1));
        Fraction shift = plain ? c.offset : e.shift;
        if (shift.num != 0) {
            auto moved = inverse ? mul(*inverse, shift) : std::nullopt;
            if (!moved)
                return meaningless("ut_scale", "The result is out of range");
            shift = *moved;
        }
        if (!scale)
            return meaningless("ut_scale", "The result is out of range");
        if (plain)
            return compat::wrap(
                "ut_scale", get(u).system,
                compat::build(get(u).system, c.dimension, *scale, shift));
        e.coefficient = std::move(*scale);
        e.shift = shift;
        return compat::wrap("ut_scale", get(u).system,
                            compat::intern(get(u).system, std::move(e)));
    });
}

ut_unit* ut_offset(const ut_unit* u, double offset) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_offset", u))
            return nullptr;
        if (offset == 0)
            return copy(u);
        Expression e = node(u).expression;
        if (e.dated)
            return meaningless("ut_offset", "Times have no other offset");
        auto f = fraction(offset);
        auto shift = f ? add(e.shift, *f) : std::nullopt;
        if (!shift)
            return meaningless("ut_offset", "The offset is out of range");
        e.shift = *shift;
        return compat::wrap("ut_offset", get(u).system,
                            compat::intern(get(u).system, std::move(e)));
    });
}

ut_unit* ut_offset_by_time(const ut_unit* u, double origin) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_offset_by_time", u))
            return nullptr;
        if (!get(u).system->has_second) {
            compat::fail(UT_NO_SECOND,
                         "ut_offset_by_time(): The system has no second");
            return nullptr;
        }
        if (!is_time(u) || node(u).canon->is_point())
            return meaningless(
                "ut_offset_by_time",
                "'" + get(u).unit.str() + "' is not a unit of time");
        Expression e = node(u).expression;
        auto f = fraction(origin);
        auto shift = f ? add(*f, {static_cast<std::int64_t>(compat::epoch), 1})
                       : std::nullopt;
        if (!shift)
            return meaningless("ut_offset_by_time",
                               "The origin is out of range");
        e.shift = *shift;
        e.dated = true;
        return compat::wrap("ut_offset_by_time", get(u).system,
                            compat::intern(get(u).system, std::move(e)));
    });
}

ut_unit* ut_multiply(const ut_unit* a, const ut_unit* b) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!together("ut_multiply", a, b))
            return nullptr;
        if (is_one(a) || is_one(b))
            return copy(is_one(a) ? b : a);
        // A level is only multiplied by the scale of units without dimension
        if (is_level(b) && !is_level(a))
            std::swap(a, b);
        if (const Canon& c = *node(b).canon;
            is_level(a) && !is_level(b) && ut_is_dimensionless(b))
            return ut_scale(compat::shape_of(c).scale, a);
        return compat::wrap("ut_multiply", get(a).system,
                            try_multiply(factor(a), factor(b)));
    });
}

ut_unit* ut_invert(const ut_unit* u) {
    return guard<ut_unit*>(nullptr, [&] {
        return given("ut_invert", u) ? power("ut_invert", u, -1) : nullptr;
    });
}

ut_unit* ut_divide(const ut_unit* a, const ut_unit* b) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!together("ut_divide", a, b))
            return nullptr;
        if (is_one(b))
            return copy(a);
        return compat::wrap("ut_divide", get(a).system,
                            try_divide(factor(a), factor(b)));
    });
}

ut_unit* ut_raise(const ut_unit* u, int k) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_raise", u))
            return nullptr;
        if (k < -255 || k > 255) {
            compat::fail(UT_BAD_ARG, "ut_raise(): Invalid power argument");
            return nullptr;
        }
        if (k == 0)
            return ut_get_dimensionless_unit_one(get(u).system);
        return k == 1 ? copy(u) : power("ut_raise", u, k);
    });
}

ut_unit* ut_root(const ut_unit* u, int k) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_root", u))
            return nullptr;
        if (k < 1 || k > 255) {
            compat::fail(UT_BAD_ARG, "ut_root(): Invalid root argument");
            return nullptr;
        }
        return k == 1 ? copy(u) : power("ut_root", u, udu::Rational(1, k));
    });
}

ut_unit* ut_log(double base, const ut_unit* reference) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!given("ut_log", reference))
            return nullptr;
        if (!(base > 1)) {
            compat::fail(UT_BAD_ARG, "ut_log(): Invalid logarithmic base");
            return nullptr;
        }
        return compat::wrap("ut_log", get(reference).system,
                            try_log(get(reference).unit, base));
    });
}

ut_unit* ut_parse(const ut_system* s, const char* string,
                  ut_encoding encoding) {
    return guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!s || !string) {
            compat::set(UT_BAD_ARG);
            return nullptr;
        }
        const std::string text = with_underscores(
            encoding == UT_LATIN1 ? compat::from_latin1(string) : string);
        const auto space = [](char c) {
            return c == ' ' || (c >= '\t' && c <= '\r');
        };
        if (!text.empty() && (space(text.front()) || space(text.back()))) {
            compat::set(UT_SYNTAX);
            return nullptr;
        }
        auto u = compat::read(*s, text);
        if (!u && u.error().code != udu::Errc::invalid_utf8) {
            const compat::Modern other = compat::modern(*s, text);
            if (other.text != text)
                if (auto again = compat::read(*s, other.text))
                    u = again;
            if (u && other.shift != 0) {
                Expression e = Access::node(*u)->expression;
                e.shift = add(e.shift, {other.shift, 1}).value();
                u = compat::intern(const_cast<ut_system*>(s), std::move(e));
            }
        }
        if (!u) {
            // Programs try texts that may not be units: without a message
            compat::set(status_of(u.error(), text));
            return nullptr;
        }
        for (const Power& p : Access::node(*u)->canon->dimension)
            if (std::abs(p.exp.num) > 255) {
                compat::fail(UT_SYNTAX, "ut_parse(): Exponent out of range");
                return nullptr;
            }
        return compat::wrap("ut_parse", const_cast<ut_system*>(s), u);
    });
}

char* ut_trim(char* string, ut_encoding encoding) {
    compat::set(UT_SUCCESS);
    if (!string)
        return nullptr;
    const auto space = [&](char c) {
        return c == ' ' || (c >= '\t' && c <= '\r') ||
               (encoding == UT_LATIN1 && c == '\xa0');
    };
    char *begin = string, *end = string + std::strlen(string);
    while (begin < end && space(*begin))
        ++begin;
    while (end > begin && space(end[-1]))
        --end;
    std::memmove(string, begin, static_cast<std::size_t>(end - begin));
    string[end - begin] = '\0';
    return string;
}
