// Implements converter.h.
#include "compat.hpp"

#include <cmath>
#include <functional>
#include <variant>

namespace {

struct Linear {
    double slope = 1, intercept = 0;
};

struct Inverse {};

/// With the scale for bases without a function: log(x) = ln(x)*scale.
struct Log {
    double base;
};

struct Pow {
    double base;
};

using Step = std::variant<Linear, Inverse, Log, Pow, udu::Converter>;

struct Steps {
    std::vector<Step> steps;
};

const Steps& get(const cv_converter* c) {
    return *reinterpret_cast<const Steps*>(c);
}

cv_converter* wrap(std::vector<Step> steps) {
    return reinterpret_cast<cv_converter*>(new Steps{std::move(steps)});
}

template <class... F>
struct Overload : F... {
    using F::operator()...;
};

template <class... F>
Overload(F...) -> Overload<F...>;

double apply(const Step& step, double x) {
    return std::visit(
        Overload{[&](Linear s) { return s.slope * x + s.intercept; },
                 [&](Inverse) { return 1 / x; },
                 [&](Log s) {
                     return s.base == 2    ? std::log2(x)
                            : s.base == 10 ? std::log10(x)
                                           : std::log(x) / std::log(s.base);
                 },
                 [&](Pow s) { return std::pow(s.base, x); },
                 [&](const udu::Converter& c) { return c(x); }},
        step);
}

double apply(const Steps& s, double x) {
    for (const Step& step : s.steps)
        x = apply(step, x);
    return x;
}

template <class T>
T* convert(const cv_converter* c, const T* in, size_t count, T* out) {
    if (!c || !in || !out)
        return nullptr;
    const std::vector<Step>& steps = get(c).steps;
    std::vector<T> copy;
    const std::less<const T*> before;
    if (in != out && before(in, out + count) && before(out, in + count)) {
        copy.assign(in, in + count);
        in = copy.data();
    }
    if (steps.size() == 1)
        if (auto* u = std::get_if<udu::Converter>(&steps[0])) {
            (*u)(udu::Span<const T>(in, count), udu::Span<T>(out, count));
            return out;
        }
    for (size_t i = 0; i < count; ++i)
        out[i] = static_cast<T>(apply(get(c), static_cast<double>(in[i])));
    return out;
}

std::string number(double x) {
    char text[32];
    std::snprintf(text, sizeof text, "%g", x);
    return text;
}

/// The formula with the functions of udunits2.
std::string renamed(const udu::Converter& c, const std::string& x) {
    static const std::pair<const char*, const char*> functions[] = {
        {"log10(", "lg("},    {"log2(", "lb("},   {"log(", "ln("},
        {"10^(", "pow(10, "}, {"2^(", "pow(2, "}, {"\1", nullptr}};
    std::string out = c.expression("\1");
    for (const auto& [from, to] : functions)
        if (const std::size_t i = out.find(from); i != out.npos)
            out.replace(i, std::strlen(from), to ? to : x);
    return out;
}

/// `x` is in parentheses if it is not a single word.
std::string expression(const Step& step, const std::string& x) {
    return std::visit(
        Overload{
            [&](Linear s) {
                std::string out = s.slope == 1 ? x : number(s.slope) + "*" + x;
                if (s.intercept != 0)
                    out += (s.intercept < 0 ? " - " : " + ") +
                           number(std::fabs(s.intercept));
                return out;
            },
            [&](Inverse) { return "1/" + x; },
            [&](Log s) {
                const std::string in = x[0] == '(' ? x : "(" + x + ")";
                return s.base == 2    ? "lb" + in
                       : s.base == 10 ? "lg" + in
                       : s.base == std::exp(1.)
                           ? "ln" + in
                           : number(1 / std::log(s.base)) + "*ln" + in;
            },
            [&](Pow s) { return "pow(" + number(s.base) + ", " + x + ")"; },
            [&](const udu::Converter& c) { return renamed(c, x); }},
        step);
}

/// Whether the text is a word, or is already in parentheses.
bool is_word(const std::string& s) {
    if (s.front() != '(')
        return s.find_first_of(" +-*/(),") == s.npos;
    int depth = 0;
    std::size_t i = 0;
    do
        depth += (s[i] == '(') - (s[i] == ')');
    while (++i < s.size() && depth > 0);
    return depth == 0 && i == s.size();
}

}  // namespace

cv_converter* compat::wrap(udu::Converter c) {
    if (c.is_identity())
        return ::wrap({});
    return ::wrap({c});
}

cv_converter* cv_get_trivial() {
    return compat::guard<cv_converter*>(nullptr, [] { return wrap({}); });
}

cv_converter* cv_get_inverse() {
    return compat::guard<cv_converter*>(nullptr,
                                        [] { return wrap({Inverse{}}); });
}

cv_converter* cv_get_scale(double slope) {
    return cv_get_galilean(slope, 0);
}

cv_converter* cv_get_offset(double intercept) {
    return cv_get_galilean(1, intercept);
}

cv_converter* cv_get_galilean(double slope, double intercept) {
    return compat::guard<cv_converter*>(nullptr, [&] {
        if (slope == 1 && intercept == 0)
            return wrap({});
        return wrap({Linear{slope, intercept}});
    });
}

cv_converter* cv_get_log(double base) {
    return compat::guard<cv_converter*>(nullptr, [&]() -> cv_converter* {
        return base > 1 ? wrap({Log{base}}) : nullptr;
    });
}

cv_converter* cv_get_pow(double base) {
    return compat::guard<cv_converter*>(nullptr, [&]() -> cv_converter* {
        return base > 0 ? wrap({Pow{base}}) : nullptr;
    });
}

cv_converter* cv_combine(cv_converter* first, cv_converter* second) {
    return compat::guard<cv_converter*>(nullptr, [&]() -> cv_converter* {
        if (!first || !second)
            return nullptr;
        std::vector<Step> steps = get(first).steps;
        for (const Step& s : get(second).steps) {
            const Linear* b = std::get_if<Linear>(&s);
            Linear* a =
                steps.empty() ? nullptr : std::get_if<Linear>(&steps.back());
            if (a && b)
                *a = {a->slope * b->slope,
                      a->intercept * b->slope + b->intercept};
            else
                steps.push_back(s);
        }
        return wrap(std::move(steps));
    });
}

void cv_free(cv_converter* c) {
    delete reinterpret_cast<Steps*>(c);
}

float cv_convert_float(const cv_converter* c, float value) {
    return static_cast<float>(cv_convert_double(c, value));
}

double cv_convert_double(const cv_converter* c, double value) {
    return c ? apply(get(c), value) : NAN;
}

float* cv_convert_floats(const cv_converter* c, const float* in, size_t count,
                         float* out) {
    return compat::guard<float*>(nullptr,
                                 [&] { return convert(c, in, count, out); });
}

double* cv_convert_doubles(const cv_converter* c, const double* in,
                           size_t count, double* out) {
    return compat::guard<double*>(nullptr,
                                  [&] { return convert(c, in, count, out); });
}

int cv_get_expression(const cv_converter* c, char* buf, size_t max,
                      const char* variable) {
    return compat::guard(-1, [&] {
        if (!c || !variable || (!buf && max > 0))
            return -1;
        std::string x = *variable ? variable : "x";
        for (const Step& s : get(c).steps) {
            if (!is_word(x))
                x = "(" + x + ")";
            x = expression(s, x);
        }
        return std::snprintf(buf, max, "%s", x.c_str());
    });
}
