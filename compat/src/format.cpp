// Units as text and for visitors.
#include "compat.hpp"

#include <cmath>
#include <cstdio>

using namespace udu::detail;
using compat::Shape;

namespace {

double to_double(Fraction f) {
    return static_cast<double>(static_cast<long double>(f.num) /
                               static_cast<long double>(f.den));
}

std::string number(double x) {
    char text[32];
    std::snprintf(text, sizeof text, "%.15g", x);
    std::replace(text, text + sizeof text, ',', '.');  // locales
    return text;
}

std::string digits(int n, const char* const (&table)[10], const char* minus) {
    std::string out = n < 0 ? minus : "";
    for (char c : std::to_string(std::abs(n)))
        out += table[c - '0'];
    return out;
}

/// A base unit without a name, or a symbol, in the encoding.
struct Unnamed : std::exception {};

/// Writes units with the options of ut_format().
class Writer {
public:
    Writer(ut_system& s, unsigned options)
        : s_(s),
          encoding_(options & 3u),
          names_(options & UT_NAMES),
          definition_(options & UT_DEFINITION) {}

    std::string unit(const Canon* c) const {
        if (auto id = known(c))
            return *id;
        const Shape shape = compat::shape_of(*c);
        if (shape.type == Shape::Type::time)
            return time(*c, shape);
        std::string out;
        if (shape.type == Shape::Type::level) {
            out = shape.base == 2    ? "lb(re "
                  : shape.base == 10 ? "lg(re "
                                     : "ln(re ";
            out += reference(shape) + ")";
            if (shape.scale != 1)
                out = number(shape.scale) + " " + out;
        } else if (shape.scale == 1) {
            out = plain(shape.product);
        } else {
            out = number(shape.scale) + " " + plain(shape.product);
        }
        if (shape.offset != 0)
            out += (names_ ? " from " : " @ ") + number(shape.offset);
        return out;
    }

private:
    std::optional<std::string> known(const Canon* c) const {
        // Base units do not have another definition
        const bool base = c->type == Canon::Type::plain &&
                          c->magnitude.is_one() && c->offset.num == 0 &&
                          c->dimension.size() == 1 &&
                          c->dimension.begin()->exp == udu::Rational(1);
        if (definition_ && !base)
            return std::nullopt;
        return compat::identifier(s_, c, names_, encoding_);
    }

    /// A unit without scale.
    std::string plain(const PowerList& product) const {
        Canon c;
        c.dimension = product;
        const Canon* unit = s_.impl->intern(std::move(c));
        if (auto id = known(unit))
            return *id;
        return products(product);
    }

    /// Always with a number, unless it is the number 1.
    std::string reference(const Shape& shape) const {
        const std::string value =
            number(udu::detail::to_double(shape.reference));
        if (shape.product.empty())
            return value;
        return value + " " + plain(shape.product);
    }

    std::string base(const Power& p) const {
        const Symbol* symbol = s_.impl->base(p.base).symbol;
        if (auto id = compat::identifier(s_, symbol->canon, names_, encoding_))
            return *id;
        throw Unnamed();
    }

    std::string products(const PowerList& product) const {
        if (product.empty())
            return "1";
        const bool small = std::all_of(
            product.begin(), product.end(),
            [](const Power& p) { return std::abs(p.exp.num) <= 3; });
        if (encoding_ == UT_LATIN1 && small)
            return fraction(product);
        static constexpr const char* superscripts[10] = {
            "\u2070", "\u00b9", "\u00b2", "\u00b3", "\u2074",
            "\u2075", "\u2076", "\u2077", "\u2078", "\u2079"};
        std::string out;
        for (const Power& p : product) {
            if (!out.empty())
                out += encoding_ == UT_UTF8 ? "\u00b7" : names_ ? "-" : ".";
            out += base(p);
            if (p.exp.num == 1)
                continue;
            if (encoding_ == UT_UTF8)
                out += digits(p.exp.num, superscripts, "\u207b");
            else
                out += (names_ ? "^" : "") + std::to_string(p.exp.num);
        }
        return out;
    }

    /// Latin-1 has superscripts up to 3, but not the minus sign.
    /// The greatest exponents go first.
    std::string fraction(const PowerList& product) const {
        std::vector<Power> powers(product.begin(), product.end());
        std::stable_sort(powers.begin(), powers.end(),
                         [](const Power& a, const Power& b) {
                             return a.exp.num > b.exp.num;
                         });
        std::string above, below;
        int divisors = 0;
        for (const Power& p : powers) {
            std::string& out = p.exp.num > 0 ? above : below;
            divisors += p.exp.num < 0;
            if (!out.empty())
                out += "\xb7";
            out += base(p);
            const int n = std::abs(p.exp.num);
            out += n == 2 ? "\xb2" : n == 3 ? "\xb3" : "";
        }
        if (above.empty())
            above = "1";
        if (divisors == 0)
            return above;
        return above + "/" + (divisors > 1 ? "(" + below + ")" : below);
    }

    std::string time(const Canon& c, const Shape& shape) const {
        Canon plain;
        plain.dimension = c.dimension;
        plain.magnitude = c.magnitude;
        std::string out = unit(s_.impl->intern(std::move(plain)));
        if (out.find(' ') != out.npos)
            out = "(" + out + ")";
        int year, month, day, hour, minute;
        double second, resolution;
        ut_decode_time(shape.origin, &year, &month, &day, &hour, &minute,
                       &second, &resolution);
        const int decimals =
            resolution > 0
                ? std::max(
                      0, static_cast<int>(-std::floor(std::log10(resolution))))
                : 9;
        char text[120];
        std::snprintf(text, sizeof text,
                      names_ ? " since %d-%02d-%02d %02d:%02d:%0*.*f UTC"
                      : year < 1000 || year > 9999
                          ? " @ %d-%02d-%02d %02d:%02d:%0*.*f UTC"
                          : " @ %d%02d%02dT%02d%02d%0*.*f UTC",
                      year, month, day, hour, minute,
                      decimals > 0 ? decimals + 3 : 2, decimals, second);
        std::replace(text, text + sizeof text, ',', '.');  // locales
        return out + text;
    }

    ut_system& s_;
    unsigned encoding_;
    bool names_, definition_;
};

ut_status visit(ut_system& s, const ut_unit* u, const ut_visitor& v,
                void* arg) {
    auto pointer = [](const compat::Handle& h) {
        return reinterpret_cast<const ut_unit*>(&h);
    };
    const Canon& c = *compat::node(u).canon;
    const Shape shape = compat::shape_of(c);
    if (shape.type == Shape::Type::time) {
        const compat::Handle unit{
            compat::build(&s, c.dimension, c.magnitude).value(), &s};
        return v.visit_timestamp(u, pointer(unit), shape.origin, arg);
    }
    if (shape.type == Shape::Type::level) {
        const udu::Unit reference =
            compat::build(&s, shape.product, shape.reference).value();
        const compat::Handle below{shape.scale == 1
                                       ? reference
                                       : try_log(reference, shape.base).value(),
                                   &s};
        if (shape.scale == 1)
            return v.visit_logarithmic(u, shape.base, pointer(below), arg);
        return v.visit_galilean(u, shape.scale, pointer(below), 0, arg);
    }
    if (shape.scale != 1 || shape.offset != 0) {
        const compat::Handle below{compat::build(&s, shape.product, {}).value(),
                                   &s};
        return v.visit_galilean(u, shape.scale, pointer(below), shape.offset,
                                arg);
    }
    const PowerList& product = shape.product;
    if (product.size() == 1 && product.begin()->exp == udu::Rational(1))
        return v.visit_basic(u, arg);
    std::vector<compat::Handle> bases;
    std::vector<int> powers;
    for (const Power& p : product) {
        bases.push_back(
            {compat::build(&s, PowerList(p.base, 1), {}).value(), &s});
        powers.push_back(p.exp.num);
    }
    std::vector<const ut_unit*> pointers;
    for (const compat::Handle& h : bases)
        pointers.push_back(pointer(h));
    return v.visit_product(u, static_cast<int>(powers.size()), pointers.data(),
                           powers.data(), arg);
}

}  // namespace

Shape compat::shape_of(const Canon& c) {
    Shape s;
    s.product = c.dimension;
    if (c.type == Canon::Type::instant) {
        s.type = Shape::Type::time;
        s.scale = udu::detail::to_double(c.magnitude);
        s.origin = static_cast<double>(
            (static_cast<long double>(c.offset.num) -
             static_cast<long double>(epoch) * c.offset.den) /
            c.offset.den);
        return s;
    }
    if (c.type == Canon::Type::plain && !c.ratio) {
        s.scale = udu::detail::to_double(c.magnitude);
        s.offset = ::to_double(c.offset);
        return s;
    }
    s.type = Shape::Type::level;
    if (c.ratio)
        s.product = {};
    else
        s.reference = c.reference;
    // The magnitude is scale * ln(base)
    s.base = std::exp(1.0);
    Magnitude scale = c.magnitude;
    for (auto [constant, base] :
         {std::pair(ln2_base, 2.0), std::pair(ln10_base, 10.0)})
        for (const Power& p : c.magnitude.powers)
            if (p.base == constant && p.exp == udu::Rational(1)) {
                s.base = base;
                Magnitude ln;
                ln.powers = PowerList(constant, 1);
                scale = *combine(c.magnitude, ln, -1);
            }
    s.scale = udu::detail::to_double(scale);
    return s;
}

int ut_format(const ut_unit* u, char* buf, size_t size, unsigned options) {
    return compat::guard(-1, [&] {
        if (!u || (!buf && size > 0) || (options & 3u) == 3u) {
            compat::fail(UT_BAD_ARG, "ut_format(): Invalid argument");
            return -1;
        }
        try {
            const std::string text = Writer(*compat::get(u).system, options)
                                         .unit(compat::node(u).canon);
            return std::snprintf(buf, size, "%s", text.c_str());
        } catch (const Unnamed&) {
            compat::fail(UT_VISIT_ERROR,
                         "ut_format(): A base unit has no name or symbol");
            return -1;
        }
    });
}

ut_status ut_accept_visitor(const ut_unit* u, const ut_visitor* v, void* arg) {
    return compat::guard(UT_OS, [&] {
        if (!u || !v) {
            compat::fail(UT_BAD_ARG, "ut_accept_visitor(): NULL argument");
            return UT_BAD_ARG;
        }
        const ut_status s = visit(*compat::get(u).system, u, *v, arg);
        compat::set(s);
        return s;
    });
}
