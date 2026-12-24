#include "check.hpp"

#include <fstream>

using namespace test;

namespace {

/// Undoes the escapes of the file: \t, \n and \xHH.
std::string unescape(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 == s.size()) {
            out += s[i];
            continue;
        }
        ++i;
        if (s[i] == 'x') {
            out +=
                static_cast<char>(std::stoi(s.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            out += s[i] == 't' ? '\t' : '\n';
        }
    }
    return out;
}

/// udunits2 writes "(86400 s) @ 19700101T120000.0000000 UTC".
std::string with_since(std::string s) {
    const std::size_t at = s.find(" @ "), t = s.find('T', at + 3);
    if (s.size() < 4 || s.substr(s.size() - 4) != " UTC" || t == s.npos)
        return s;
    std::string date = s.substr(at + 3, t - at - 3), time = s.substr(t + 1);
    date.insert(date.size() - 2, "-").insert(date.size() - 5, "-");
    time.insert(4, ":").insert(2, ":");
    return s.substr(0, at) + " since " + date + " " + time;
}

udu::ParseOptions strict_options() {
    udu::ParseOptions o;
    o.strict = true;
    return o;
}

const udu::ParseOptions strict = strict_options();

}  // namespace

TEST("The 441 cases agreed with the answers of udunits2") {
    const udu::System& sys = shared();
    std::ifstream file(UDUPP_TESTS "/cases.tsv");
    std::string line;
    std::getline(file, line);
    // udunits2 is strict. By default, only one of these cases changes.
    std::string changed;
    int n = 0;
    while (std::getline(file, line)) {
        std::vector<std::string> f(1);
        for (char c : line) {
            if (c == '\t')
                f.emplace_back();
            else
                f.back() += c;
        }
        f.resize(7);
        const std::string& verdict = f[4];
        std::string input = unescape(f[1]);
        bool accepted =
            verdict == "same" || verdict == "accept" || verdict == "changed";
        auto u = sys.try_parse(input, strict), usual = sys.try_parse(input);
        if (bool(u) != bool(usual) || (u && !same_expression(*u, *usual)))
            changed += f[1] + ";";
        ++n;
        if (!check(accepted == bool(u), __FILE__, __LINE__,
                   "case '" + f[1] + "' should be " + verdict)) {
            if (!u)
                std::cerr << "    " << u.error().message << '\n';
            continue;
        }
        if (!accepted) {
            CHECK(!u.error().message.empty() &&
                  u.error().position + u.error().length <= input.size() + 1);
            continue;
        }
        // What udunits2 answered, or the explicit form if it rejects the input
        // or reads it otherwise.
        std::string expected = verdict == "same" ? f[3] : f[6];
        expected = with_since(expected);
        if (std::size_t end = expected.size();
            end > 2 && expected.substr(end - 2) == " 1")
            expected.resize(end - 2);
        auto e = sys.try_parse(expected, strict);
        if (!check(bool(e), __FILE__, __LINE__,
                   "cannot read the expected result: " + expected))
            continue;
        auto c = udu::try_converter(*u, *e);
        if (!check(bool(c), __FILE__, __LINE__,
                   "'" + f[1] + "' is not convertible to " + expected))
            continue;
        check(close((*c)(1), 1) && close((*c)(1000), 1000), __FILE__, __LINE__,
              "'" + f[1] + "' is not " + expected);
    }
    CHECK_EQ(n, 441);
    CHECK_EQ(changed, "1/2 m;");
}

TEST("A number that divides takes the next factor, unless strict") {
    const udu::System& sys = shared();

    struct Case {
        const char *text, *usual, *strict;
    };

    const Case cases[] = {
        {"ml/min/1.73m^2", "ml/(1.73 m^2 min)", "m^2 ml/(1.73 min)"},
        {"ml/min/1.73 m^2", "ml/(1.73 m^2 min)", "m^2 ml/(1.73 min)"},
        {"ml/min/1.73*m^2", "ml/(1.73 m^2 min)", "m^2 ml/(1.73 min)"},
        {"ml/min/1.73m-2", "m^2 ml/(1.73 min)", "ml/(1.73 m^2 min)"},
        {"ml/min/1.73/m^2", "ml/(1.73 m^2 min)", "ml/(1.73 m^2 min)"},
        {"ml/min/(1.73 m^2)", "ml/(1.73 m^2 min)", "ml/(1.73 m^2 min)"},
        {"m/2 s kg", "kg m/(2 s)", "kg m s/2"},
        {"m/2*3*s kg", "kg m/(6 s)", "3 kg m s/2"},
        {"m/2^2 s", "m/(4 s)", "m s/4"},
        {"m/2(s kg)", "m/(2 kg s)", "kg m s/2"},
        {"m per 2 s", "m/(2 s)", "m s/2"},
        {"m/(2) s", "m s/2", "m s/2"},
        {"1/2 m", "1/(2 m)", "m/2"},
        {"(1/2) m", "m/2", "m/2"},
        {"J/kg K", "J K/kg", "J K/kg"},
        {"m/s 2 kg", "2 kg m/s", "2 kg m/s"},
        {"(1/3) lg(re W)", "(1/3) lg(re W)", "(1/3) lg(re W)"},
        {"-(1/3) m", "-(1/3) m", "-(1/3) m"},
        {"(1/3) K @ 5", "(1/3) K @ 5", "(1/3) K @ 5"},
        {"lg(re m/2 s)", "lg(re m/(2 s))", "lg(re m s/2)"}};
    for (const Case& c : cases) {
        const udu::Unit a = sys.parse(c.text), b = sys.parse(c.text, strict);
        CHECK_EQ(a.str(), sys.parse(c.usual).str());
        CHECK_EQ(b.str(), sys.parse(c.strict).str());
        // What is written has a single reading.
        for (udu::Unit u : {a, b}) {
            CHECK(same_expression(sys.parse(u.str()), u));
            CHECK(same_expression(sys.parse(u.str(), strict), u));
        }
    }
    CHECK_EQ(outcome(sys.try_parse("1/2 dBm")), "level_in_operation");
    const udu::Unit large = sys.parse("7e300*7e8/11e9 m");  // 49e308/11e9
    CHECK(same_expression(sys.parse(large.str()), large));
}

TEST("Strict definitions") {
    // Definitions are read in one way or the other, and XML is strict.
    for (bool s : {false, true}) {
        udu::System other;
        udu::Definition d;
        d.names = {"clearance"};
        d.def = "ml/min/1.73 m^2";
        d.strict = s;
        CHECK_EQ(outcome(other.try_install(d)), "ok");
        CHECK(other.parse("clearance") == other.parse(d.def, {{}, s}));
        CHECK(other.parse("clearance") != other.parse(d.def, {{}, !s}));
    }
    udu::System xml;
    CHECK_EQ(outcome(xml.try_load(
                 "<unit-system><unit><def>m/2 s</def><symbol>zz</symbol>"
                 "</unit></unit-system>",
                 "test")),
             "ok");
    CHECK(xml.parse("zz") == xml.parse("(1/2) m s"));
    // Files in Latin-1 say so
    const std::string rest =
        "<unit-system><unit><def>7 m</def><aliases><symbol>\xe5q</symbol>"
        "</aliases></unit></unit-system>";
    CHECK_EQ(outcome(xml.try_load(
                 "<?xml version='1.0' encoding='ISO-8859-1'?>" + rest, "test")),
             "ok");
    CHECK(xml.parse("\u00e5q") == xml.parse("7 m"));
    CHECK(outcome(xml.try_load("<?xml version='1.0'?>" + rest, "test")) !=
          "ok");
}

TEST("The built-in database is the same if strict") {
    const udu::System& sys = shared();
    for (const udu::Entry& e : sys.entries())
        if (!e.definition.def.empty())
            CHECK(sys.parse(e.definition.def) ==
                  sys.parse(e.definition.def, strict));
}
