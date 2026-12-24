// Runs the tests. Usage: udupp_tests [<file without extension>]
#include "check.hpp"

namespace test {

namespace {

struct Case {
    std::string file, title;
    void (*run)();
};

/// In a function, as tests are added before main().
std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

int checks = 0, failures = 0;
const Case* running = nullptr;

/// "dates" for /some/path/dates.cpp.
std::string stem(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    const std::string file =
        slash == std::string::npos ? path : path.substr(slash + 1);
    return file.substr(0, file.rfind('.'));
}

}  // namespace

bool check(bool ok, const char* file, int line, const std::string& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << file << ':' << line << ": [" << running->title << "] "
                  << what << '\n';
    }
    return ok;
}

Register::Register(const char* file, const char* title, void (*run)()) {
    cases().push_back({stem(file), title, run});
}

const udu::System& shared() {
    static const udu::System system;
    return system;
}

udu::Unit u(const std::string& text) {
    return shared().parse(text);
}

const char* name(udu::Errc c) {
    static const char* names[] = {"syntax",
                                  "invalid_utf8",
                                  "unknown_identifier",
                                  "invalid_date",
                                  "not_convertible",
                                  "reciprocal_only",
                                  "offset_in_operation",
                                  "level_in_operation",
                                  "overflow",
                                  "wrong_base",
                                  "already_defined",
                                  "circular_definition",
                                  "invalid_database",
                                  "not_installed",
                                  "different_systems",
                                  "size_mismatch",
                                  "null_unit"};
    return names[static_cast<int>(c)];
}

}  // namespace test

int main(int argc, char** argv) {
    const std::string only = argc > 1 ? argv[1] : "";
    int run = 0;
    for (const test::Case& c : test::cases()) {
        if (!only.empty() && only != c.file)
            continue;
        ++run;
        test::running = &c;
        try {
            c.run();
        } catch (const std::exception& e) {
            test::check(false, c.file.c_str(), 0,
                        std::string("exception: ") + e.what());
        }
    }
    std::cout << run << " tests, " << test::checks << " checks, "
              << test::failures << " failures\n";
    return test::failures != 0 || run == 0;
}
