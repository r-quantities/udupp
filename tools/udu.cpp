// udu: converts between units from the command line, in the manner of udunits2.
#include <udu/udu.hpp>

#include <cmath>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string>

#ifdef _WIN32
#include <io.h>

static bool interactive() {
    return _isatty(_fileno(stdin)) != 0;
}
#else
#include <unistd.h>

static bool interactive() {
    return isatty(STDIN_FILENO) != 0;
}
#endif

namespace {

const char usage[] = R"(Usage:
    udu -h | --version
    udu [-A|-U] [-r] [-R] [-S] [-H <have>] [-W <want>]
        [-x <file>]... [<database>]

    -H <have>   Unit to convert from, with an optional amount: "20 degC".
    -W <want>   Unit to convert to. An empty string asks for the definition
                of <have>. Without -H or -W, they are read from standard
                input.
    -R          Allow reciprocal conversions, such as s to Hz.
    -S          Strictly from left to right: m/2 s is (m/2) s, not m/(2 s).
    -A          ASCII output (default).
    -U          Unicode output: m² instead of m^2.
    -r          Report the identifiers of the database with two readings.
    -x <file>   Load more units on top of the database.
    <database>  File used instead of the built-in database, in the udu++
                format or in the XML of udunits2.

Exit status: 0 if everything was converted, 1 otherwise, 2 for a wrong usage.
)";

struct Options {
    std::optional<std::string> have, want, database;
    std::vector<std::string> extra;
    bool report = false, reciprocal = false;
    udu::ParseOptions parse;
    udu::Format format;
};

struct Amount {
    double value = 1;
    bool given = false;
    std::string text;  // of the unit
    udu::Unit unit;
};

void complain(const std::string& message) {
    std::cout.flush();
    std::cerr << "udu: " << message << '\n';
}

/// The message, the text and a line pointing at the problem.
void explain(const udu::Error& e, const std::string& text,
             std::size_t shift = 0) {
    complain(e.message);
    if (e.length > 0 || e.position > 0) {
        auto columns = [](const std::string& s) {  // UTF-8 characters
            std::size_t n = 0;
            for (char c : s)
                n += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
            return n;
        };
        std::size_t start = e.position + shift;
        std::cerr << "    " << text << "\n    "
                  << std::string(columns(text.substr(0, start)), ' ')
                  << std::string(
                         std::max<std::size_t>(
                             columns(text.substr(std::min(start, text.size()),
                                                 e.length)),
                             1),
                         '^')
                  << '\n';
    }
    if (!e.suggestion.empty())
        std::cerr << "    Did you mean '" << e.suggestion << "'?\n";
}

std::string number(double x) {
    char buffer[40];
    std::snprintf(buffer, sizeof buffer, "%.15g", x);
    return buffer;
}

/// "20 degC" is an amount and a unit; "1/2 m" and "10^3 m" are only a unit.
bool read_amount(const udu::System& system, const std::string& text,
                 udu::ParseOptions options, Amount& out) {
    std::size_t start = text.find_first_not_of(" \t"), end = 0;
    out = {};
    out.text = text;
    if (start != std::string::npos &&
        std::string("+-.0123456789").find(text[start]) != std::string::npos) {
        std::size_t i = start + (text[start] == '+' || text[start] == '-');
        auto digits = [&] {
            std::size_t n = i;
            while (i < text.size() && text[i] >= '0' && text[i] <= '9')
                ++i;
            return i - n;
        };
        std::size_t n = digits();
        if (i < text.size() && text[i] == '.') {
            ++i;
            n += digits();
        }
        if (n > 0) {
            end = i;
            if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
                ++i;
                if (i < text.size() && (text[i] == '+' || text[i] == '-'))
                    ++i;
                if (digits() > 0)
                    end = i;
            }
        }
        std::size_t rest =
            end ? std::min(text.find_first_not_of(" \t", end), text.size()) : 0;
        auto starts_unit = [](unsigned char c) {
            return c == '(' || c == '%' || c == '\'' || c == '"' || c == '_' ||
                   ((c | 32) >= 'a' && (c | 32) <= 'z');
        };
        bool other = rest < text.size() &&
                     static_cast<unsigned char>(text[rest]) >= 0x80;
        if (end && (rest == text.size() ||
                    starts_unit(static_cast<unsigned char>(text[rest])) ||
                    (other && system.try_parse(text.substr(rest), options)))) {
            double value = std::strtod(text.c_str() + start, nullptr);
            if (std::isfinite(value)) {
                out.value = value;
                out.given = true;
                out.text = text.substr(rest);
            }
        }
    }
    auto unit = system.try_parse(out.text, options);
    if (!unit) {
        explain(unit.error(), text, text.size() - out.text.size());
        return false;
    }
    out.unit = *unit;
    return true;
}

/// "0.1 lg(re 0.001 kg m^2/s^3)" for dBm, with the logarithm that needs the
/// shortest number.
bool define_level(const udu::System& system, const Amount& have,
                  const Options& o) {
    const udu::Unit base = have.unit.base();
    auto quantity = udu::try_converter(have.unit, base);
    if (!quantity) {
        explain(quantity.error(), have.text);
        return false;
    }
    std::string scale, function;
    for (const char* name : {"lg", "ln", "lb"}) {
        const udu::Unit one = system.parse(std::string(name) + "(re 1)");
        std::string s = number(udu::converter(have.unit.difference(), one)(1));
        if (function.empty() || s.size() < scale.size()) {
            scale = s;
            function = name;
        }
    }
    const bool level = have.unit.kind() == udu::Kind::logarithmic;
    std::string reference = level ? number((*quantity)(0)) : "1";
    const std::string name = level ? base.str(o.format) : "1";
    if (reference == "1" && name != "1")
        reference = name;
    else if (name != "1")
        reference += " " + name;
    std::cout << "    " << (scale == "1" ? "" : scale + " ") << function
              << "(re " << reference << ")\n";
    return true;
}

bool define(const udu::System& system, const Amount& have, const Options& o) {
    const bool ratio = !have.given && have.unit.terms().size() == 1 &&
                       have.unit.base() == system.parse("ln(re 1)");
    if (!have.given && (have.unit.kind() == udu::Kind::logarithmic || ratio))
        return define_level(system, have, o);
    udu::Unit base = have.unit.base();
    auto to_base = udu::try_converter(have.unit, base);
    if (!to_base) {
        explain(to_base.error(), have.text);
        return false;
    }
    std::string name = base.str(o.format);
    if (have.given) {
        std::cout << "    " << number((*to_base)(have.value)) << ' ' << name
                  << '\n';
        return true;
    }
    // value in base units = scale * (value + offset)
    const udu::Unit difference = have.unit.difference();
    auto scale = udu::try_converter(difference, difference.base());
    if (!scale) {
        explain(scale.error(), have.text);
        return false;
    }
    std::string out = number((*scale)(1));
    name = difference.base().str(o.format);
    if (out == "1" && name != "1")
        out = name;
    else if (name != "1")
        out += " " + name;
    if (have.unit.kind() == udu::Kind::offset)
        out += " @ " + number((*to_base)(0) / (*scale)(1));
    if (have.unit.kind() == udu::Kind::time)
        out += " since " + have.unit.origin();
    std::cout << "    " << out << '\n';
    return true;
}

std::string wrap(const std::string& s, const char* special) {
    return s.find_first_of(special) == std::string::npos ? s : "(" + s + ")";
}

bool convert(const Amount& have, const std::string& want, udu::Unit unit,
             const Options& o) {
    udu::ConvertOptions options;
    options.allow_reciprocal = o.reciprocal;
    auto c = udu::try_converter(have.unit, unit, options);
    if (!c) {
        complain(c.error().message);
        if (c.error().code == udu::Errc::reciprocal_only)
            std::cerr << "    Use -R to allow it.\n";
        return false;
    }
    std::string from = have.text.empty() ? "1" : have.text;
    std::cout << "    " << number(have.value) << ' ' << from << " = "
              << number((*c)(have.value)) << ' ' << wrap(want, " \t") << '\n';
    std::cout << "    x/" << wrap(want, " \t/") << " = "
              << c->expression("(x/" + wrap(from, " \t/") + ")") << '\n';
    return true;
}

/// A line of standard input, or nullopt at the end.
std::optional<std::string> ask(const char* prompt) {
    if (interactive())
        std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line))
        return std::nullopt;
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return line;
}

int run(const udu::System& system, const Options& o) {
    bool ok = true;
    for (;;) {
        std::optional<std::string> have = o.have ? o.have : ask("You have: ");
        if (!have)
            break;
        if (!o.have && have->find_first_not_of(" \t") == std::string::npos)
            continue;
        Amount amount;
        bool good = read_amount(system, *have, o.parse, amount);
        if (!good) {
            ok = false;
            if (o.have)
                break;
            continue;
        }
        for (;;) {
            std::optional<std::string> want =
                o.want ? o.want : ask("You want: ");
            if (!want)
                return ok ? 0 : 1;
            if (want->find_first_not_of(" \t") == std::string::npos) {
                ok = define(system, amount, o) && ok;
                break;
            }
            auto unit = system.try_parse(*want, o.parse);
            if (unit) {
                ok = convert(amount, *want, *unit, o) && ok;
                break;
            }
            explain(unit.error(), *want);
            ok = false;
            if (o.want)
                break;
        }
        if (o.have && o.want)
            break;
    }
    return ok ? 0 : 1;
}

void report(const udu::System& system) {
    for (const udu::Entry& e : system.entries()) {
        auto check = [&](const std::string& id) {
            udu::Lookup l = system.lookup(id);
            if (!l.hidden)
                return;
            const udu::Definition& d = l.hidden->definition;
            std::cerr << "udu: '" << id << "' hides a prefixed '"
                      << (d.names.empty() ? d.symbols[0] : d.names[0].singular)
                      << "'\n";
        };
        for (const std::string& s : e.definition.symbols)
            check(s);
        for (const udu::Name& n : e.definition.names)
            check(n.singular);
    }
}

int wrong_usage(const std::string& message) {
    complain(message);
    std::cerr << usage;
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            std::cout << usage;
            return 0;
        }
        if (arg == "--version") {
            std::cout << "udu " << udu::version() << '\n';
            return 0;
        }
        if (arg == "-H" || arg == "-W" || arg == "-x") {
            if (++i == argc)
                return wrong_usage(arg + " needs a value.");
            if (arg == "-H")
                o.have = argv[i];
            else if (arg == "-W")
                o.want = argv[i];
            else
                o.extra.push_back(argv[i]);
        } else if (arg == "-A") {
            o.format.unicode = false;
        } else if (arg == "-U") {
            o.format.unicode = true;
        } else if (arg == "-r") {
            o.report = true;
        } else if (arg == "-R") {
            o.reciprocal = true;
        } else if (arg == "-S") {
            o.parse.strict = true;
        } else if (arg == "-L") {
            return wrong_usage(
                "Latin-1 is not supported: input and output are UTF-8.");
        } else if (arg.size() > 1 && arg[0] == '-') {
            return wrong_usage("Unknown option " + arg + ".");
        } else if (o.database) {
            return wrong_usage(
                "Only one database can be given: use -x to add more units.");
        } else {
            o.database = arg;
        }
    }
    try {
        udu::System system = o.database ? udu::System::empty() : udu::System();
        if (o.database)
            system.try_load_file(*o.database).value();
        for (const std::string& file : o.extra)
            system.try_load_file(file).value();
        if (o.report)
            report(system);
        return run(system, o);
    } catch (const std::exception& e) {
        complain(e.what());
        return 1;
    }
}
