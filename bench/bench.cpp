// Compares the speed of udu++ with udunits2.
//
// Usage: udupp_bench [file.md]. The tables are written to the standard output
// or, if there is a file, between these two lines of it:
//
//     <!-- benchmark: begin -->
//     <!-- benchmark: end -->
#include <udu/udu.hpp>

extern "C" {
#include <udunits2.h>
}

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

volatile double sink;

/// Nanoseconds per operation.
struct Time {
    double mean = 0;
    double deviation = 0;  ///< standard deviation of the runs
};

/// Nanoseconds that `calls` consecutive calls take.
template <class F>
double elapsed(int calls, F& f) {
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < calls; ++i)
        f(i);
    std::chrono::duration<double, std::nano> d =
        std::chrono::steady_clock::now() - start;
    return d.count();
}

Time summary(const std::vector<double>& times) {
    const double n = static_cast<double>(times.size());
    Time t;
    for (double x : times)
        t.mean += x / n;
    for (double x : times)
        t.deviation += (x - t.mean) * (x - t.mean) / (n - 1);
    t.deviation = std::sqrt(t.deviation);
    return t;
}

/// Repeats `f(i)`. The clock is read around as many calls as needed for a run
/// to take at least 5 ms, so its resolution does not matter. `each` is the
/// operations of a call.
template <class F>
class Repeat {
public:
    explicit Repeat(F f, double each = 1) : f_(f), each_(each) {
        constexpr double shortest = 5e6;
        double t = elapsed(calls_, f_);
        while (t < shortest) {
            calls_ = t < shortest / 10
                         ? calls_ * 10
                         : static_cast<int>(calls_ * 1.2 * shortest / t) + 1;
            t = elapsed(calls_, f_);
        }
    }

    /// Nanoseconds per operation.
    double run() { return elapsed(calls_, f_) / calls_ / each_; }

private:
    F f_;
    double each_;
    int calls_ = 1;
};

/// `x` with the decimals that give three significant digits to `like`.
std::string number(double x, double like) {
    const int decimals = like < 1 ? 3 : like < 10 ? 2 : like < 100 ? 1 : 0;
    char text[32];
    std::snprintf(text, sizeof text, "%.*f", decimals, x);
    return text;
}

std::string shown(Time t) {
    double scale = 1;
    const char* unit = " ns";
    if (t.mean >= 1e6) {
        scale = 1e6;
        unit = " ms";
    } else if (t.mean >= 1e3) {
        scale = 1e3;
        unit = " µs";
    }
    const double mean = t.mean / scale;
    return number(mean, mean) + " (" + number(t.deviation / scale, mean) + ")" +
           unit;
}

class Table {
public:
    explicit Table(const std::string& title) {
        out_ << "| " << title
             << " | udunits2 | udu++ | Ratio |\n|---|---:|---:|---:|\n";
    }

    /// The runs of both alternate, so that changes in the speed of the computer
    /// affect them alike.
    template <class Old, class New>
    void row(const std::string& what, Old old, New now) {
        std::vector<double> a, b;
        for (int i = 0; i < runs; ++i) {
            a.push_back(old.run());
            b.push_back(now.run());
        }
        const Time x = summary(a), y = summary(b);
        const double ratio = x.mean / y.mean;
        out_ << "| " << what << " | " << shown(x) << " | " << shown(y) << " | "
             << number(ratio, ratio < 1 ? 1 : ratio) << " |\n";
        std::cerr << what << '\n';
    }

    /// For what udunits2 does not have.
    template <class New>
    void row(const std::string& what, New now) {
        std::vector<double> b;
        for (int i = 0; i < runs; ++i)
            b.push_back(now.run());
        out_ << "| " << what << " | – | " << shown(summary(b)) << " | – |\n";
        std::cerr << what << '\n';
    }

    std::string str() const { return out_.str(); }

private:
    static constexpr int runs = 21;
    std::ostringstream out_;
};

std::string processor() {
    std::ifstream info("/proc/cpuinfo");
    for (std::string line; std::getline(info, line);)
        if (line.rfind("model name", 0) == 0)
            return line.substr(line.find(':') + 2);
    return "unknown processor";
}

std::string conditions() {
    char date[16];
    const std::time_t now = std::time(nullptr);
    std::strftime(date, sizeof date, "%Y-%m-%d", std::localtime(&now));
#ifdef __clang__
    const std::string compiler = "Clang " __clang_version__;
#elif defined(__GNUC__)
    const std::string compiler = "GCC " __VERSION__;
#else
    const std::string compiler = "unknown compiler";
#endif
    return "Measured on " + std::string(date) +
           " with udu++ " BENCH_VERSION ", " BENCH_UDUNITS2 ", " + compiler +
           " and " + processor() + ".\n";
}

/// Reads texts that are all different. Each run has a new system, which does
/// not remember them.
class ReadNew {
public:
    explicit ReadNew(const std::vector<std::string>& texts) : texts_(texts) {}

    double run() {
        const udu::System sys;
        auto read = [&](int i) {
            sink = bool(sys.try_parse(texts_[static_cast<std::size_t>(i)]));
        };
        const int calls = static_cast<int>(texts_.size());
        return elapsed(calls, read) / calls;
    }

private:
    const std::vector<std::string>& texts_;
};

template <class F>
void read_new(Table& table, const char* what, ut_system* old, F text) {
    constexpr int calls = 5000;
    std::vector<std::string> texts;
    const udu::System check;
    for (int i = 0; i < calls; ++i) {
        texts.push_back(text(i));
        ut_unit* u = ut_parse(old, texts.back().c_str(), UT_UTF8);
        if (!u || !check.try_parse(texts.back()))
            throw std::runtime_error("'" + texts.back() + "' cannot be read");
        ut_free(u);
    }
    table.row(what, Repeat([&](int i) {
                  const auto& t = texts[static_cast<std::size_t>(i % calls)];
                  ut_free(ut_parse(old, t.c_str(), UT_UTF8));
              }),
              ReadNew(texts));
}

std::string units(ut_system* s, const udu::System& sys) {
    Table table("Operation");
    table.row("Load the database",
              Repeat([](int) { ut_free_system(ut_read_xml(nullptr)); }),
              Repeat([](int) { udu::System x; }));

    for (const char* t : {"km/h", "W/(m2 K)"})
        table.row("Read `" + std::string(t) + "`, seen before",
                  Repeat([&](int) { ut_free(ut_parse(s, t, UT_UTF8)); }),
                  Repeat([&](int) { sink = bool(sys.try_parse(t)); }));

    read_new(table, "Read `kg m2/s3`, new", s, [](int i) {
        return "kg" + std::to_string(i / 400 + 2) + " m" +
               std::to_string(i / 20 % 20 + 2) + "/s" +
               std::to_string(i % 20 + 2);
    });
    read_new(table, "Read `days since 1970-01-01 12:00`, new", s, [](int i) {
        return "days since " + std::to_string(1700 + i / 336) + "-" +
               std::to_string(i / 28 % 12 + 1) + "-" +
               std::to_string(i % 28 + 1) + " 12:00";
    });
    read_new(table, "Read `lg(re 1 mW)`, new", s,
             [](int i) { return "lg(re " + std::to_string(i + 1) + " mW)"; });

    ut_unit *km = ut_parse(s, "km", UT_UTF8), *h = ut_parse(s, "h", UT_UTF8),
            *f = ut_parse(s, "degF", UT_UTF8),
            *c = ut_parse(s, "degC", UT_UTF8), *speed = ut_divide(km, h);
    const udu::Unit x = sys.parse("km"), y = sys.parse("h"),
                    p = sys.parse("degF"), q = sys.parse("degC"), z = x / y;

    char buffer[128];
    udu::Format format;
    format.unicode = true;
    table.row("Write `km/h`", Repeat([&](int) {
                  sink = ut_format(speed, buffer, sizeof buffer, UT_ASCII);
              }),
              Repeat([&](int) { sink = static_cast<double>(z.str().size()); }));
    table.row(
        "Write `km/h` with a format", Repeat([&](int) {
            sink = ut_format(speed, buffer, sizeof buffer, UT_UTF8);
        }),
        Repeat([&](int) { sink = static_cast<double>(z.str(format).size()); }));

    table.row("Divide `km` by `h`, repeated",
              Repeat([&](int) { ut_free(ut_divide(km, h)); }),
              Repeat([&](int) { sink = bool(try_divide(x, y)); }));
    {
        // More pairs than each thread remembers
        std::vector<udu::Unit> now;
        std::vector<ut_unit*> old;
        for (int i = 1; i <= 600; ++i) {
            std::string t = "km^" + std::to_string(i % 20 + 1) + "/h^" +
                            std::to_string(i % 30 + 1);
            now.push_back(sys.parse(t));
            old.push_back(ut_parse(s, t.c_str(), UT_UTF8));
        }
        auto left = [](int i) {
            return static_cast<std::size_t>(i % 600);
        };
        auto right = [](int i) {
            return static_cast<std::size_t>(std::int64_t{i} * 7919 % 600);
        };
        table.row("Multiply, 600 different pairs", Repeat([&](int i) {
                      ut_free(ut_multiply(old[left(i)], old[right(i)]));
                  }),
                  Repeat([&](int i) {
                      sink = bool(try_multiply(now[left(i)], now[right(i)]));
                  }));
        for (ut_unit* u : old)
            ut_free(u);
    }
    table.row("Compare `degF` with `degC`",
              Repeat([&](int) { sink = ut_compare(f, c); }),
              Repeat([&](int) { sink = p == q; }));
    table.row("Create the converter of `degF` to `degC`, repeated",
              Repeat([&](int) { cv_free(ut_get_converter(f, c)); }),
              Repeat([&](int) { sink = bool(try_converter(p, q)); }));
    for (ut_unit* u : {km, h, f, c, speed})
        ut_free(u);
    return table.str();
}

std::string values(ut_system* s, const udu::System& sys) {
    // Both arrays fit in the cache of a core: the time is that of computing
    constexpr std::size_t n = 10000;
    std::vector<double> in(n, 20.0), out(n), other(n);
    Table table("Time per element");

    const std::string dbm = "0.1 lg(re 1 mW)";
    for (const auto& [from, to] :
         {std::pair<std::string, std::string>("km", "m"),
          {"m", "km"},
          {"mile", "km"},
          {"degC", "K"},
          {"degF", "degC"},
          {dbm, "W"},
          {"W", dbm}}) {
        ut_unit *a = ut_parse(s, from.c_str(), UT_UTF8),
                *b = ut_parse(s, to.c_str(), UT_UTF8);
        cv_converter* old = ut_get_converter(a, b);
        const udu::Converter now =
            udu::converter(sys.parse(from), sys.parse(to));
        auto name = [&](const std::string& u) {
            return u == dbm ? std::string("`dBm`") : "`" + u + "`";
        };
        table.row(
            "Convert " + name(from) + " to " + name(to),
            Repeat(
                [&](int) { cv_convert_doubles(old, in.data(), n, out.data()); },
                n),
            Repeat([&](int) { now(in, udu::Span<double>(out)); }, n));
        cv_free(old);
        ut_free(a);
        ut_free(b);
    }

    // One unit per element
    const std::vector<udu::Unit> units{sys.parse("m"), sys.parse("km"),
                                       sys.parse("mile"), sys.parse("ft")};
    std::vector<std::int32_t> ids(n), out_ids(n);
    for (std::size_t i = 0; i < n; ++i)
        ids[i] = static_cast<std::int32_t>(i * 7919 % 101 % 4);
    udu::Mixed mixed;
    mixed.values = in;
    mixed.ids = ids;
    mixed.units = units;
    const udu::Unit m = units[0];
    table.row("Convert four mixed units to `m`",
              Repeat([&](int) { convert(mixed, m, out); }, n));
    table.row("Multiply mixed units",
              Repeat(
                  [&](int) {
                      sink = static_cast<double>(
                          multiply(mixed, mixed, out, out_ids).size());
                  },
                  n));
    table.row("Prepare a sum of mixed units",
              Repeat(
                  [&](int) {
                      sink = static_cast<double>(combine(mixed, mixed,
                                                         udu::Operation::add,
                                                         out, other, out_ids)
                                                     .size());
                  },
                  n));
    return table.str();
}

/// Replaces what is between the two marks.
bool write(const char* path, const std::string& tables) {
    const std::string begin = "<!-- benchmark: begin -->\n",
                      end = "<!-- benchmark: end -->";
    std::ifstream in(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(in), {}};
    const std::size_t from = text.find(begin);
    const std::size_t to =
        from == std::string::npos ? from : text.find(end, from);
    if (to == std::string::npos) {
        std::cerr << path << ": the marks of the benchmark are missing\n";
        return false;
    }
    const std::size_t start = from + begin.size();
    text.replace(start, to - start, "\n" + tables + "\n");
    in.close();
    std::ofstream out(path, std::ios::binary);
    out << text;
    out.close();
    if (!out)
        std::cerr << path << ": cannot be written\n";
    return bool(out);
}

}  // namespace

int main(int argc, char** argv) {
#ifndef NDEBUG
    if (argc > 1) {
        std::cerr << "Build in Release mode to update the documentation\n";
        return 1;
    }
#endif
    ut_set_error_message_handler(ut_ignore);
    ut_system* s = ut_read_xml(nullptr);
    if (!s) {
        std::cerr << "The database of udunits2 cannot be read\n";
        return 1;
    }
    const udu::System sys;
    const std::string first = units(s, sys), second = values(s, sys);
    ut_free_system(s);
    const std::string tables = conditions() + "\n" + first + "\n" + second;
    if (argc > 1)
        return write(argv[1], tables) ? 0 : 1;
    std::cout << tables;
}
