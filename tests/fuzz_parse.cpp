// libFuzzer target. The first byte chooses between a unit and a database.
#include <udu/udu.hpp>

#include <cstdio>
#include <cstdlib>
#include <string>

static void require(bool ok, const std::string& what) {
    if (ok)
        return;
    std::fprintf(stderr, "violated: %s\n", what.c_str());
    std::abort();
}

extern "C" int LLVMFuzzerTestOneInput(const unsigned char* data,
                                      std::size_t size) {
    if (size == 0)
        return 0;
    std::string text(reinterpret_cast<const char*>(data) + 1, size - 1);
    if (data[0] == '!') {
        udu::System s = udu::System::empty();
        auto r = s.try_load(text, "fuzz");
        require(r || !r.error().message.empty(), "an error has a message");
        return 0;
    }
    // Nodes are never freed, so start again from time to time.
    static udu::System* sys = nullptr;
    static int used = 0;
    if (!sys || ++used % 100000 == 0) {
        delete sys;
        sys = new udu::System;
    }
    auto u = sys->try_parse(text);
    if (!u) {
        const udu::Error& e = u.error();
        require(!e.message.empty() && e.position + e.length <= text.size(),
                "the error points inside the text");
        return 0;
    }
    udu::ParseOptions strict;
    strict.strict = true;
    std::string s = u->str();
    auto again = sys->try_parse(s, strict);
    require(again && same_expression(*again, *u),
            "strict round trip of '" + text + "' as '" + s + "'");
    if (auto other = sys->try_parse(text, strict)) {
        again = sys->try_parse(other->str());
        require(again && same_expression(*again, *other),
                "round trip of '" + text + "', read strictly");
    }
    again = sys->try_parse(s);
    require(again && same_expression(*again, *u),
            "round trip of '" + text + "' as '" + s + "'");
    udu::Format f;
    f.unicode = f.negative_exponents = true;
    f.separator = "·";
    std::string shown = u->str(f);
    again = sys->try_parse(shown);
    require(again && same_expression(*again, *u),
            "round trip of '" + text + "' as '" + shown + "'");
    f = {};
    f.caret = false;
    f.negative_exponents = text.size() % 2 != 0;
    shown = u->str(f);
    again = sys->try_parse(shown);
    require(again && same_expression(*again, *u),
            "round trip of '" + text + "' as '" + shown + "'");
    require(with_symbols(*u) == *u, "symbols keep the meaning");
    require(with_names(*u) == *u, "names keep the meaning");
    require(named(*u) == *u, "a named unit has the same meaning");
    for (double base : {2.0, 10.0, 3.0}) {
        auto level = try_log(*u, base);
        if (!level)
            continue;
        again = sys->try_parse(level->str());
        require(again && same_expression(*again, *level),
                "round trip of the logarithm of '" + text + "'");
        auto back = try_exp(*level, base);
        require(!back || *back == u->difference(),
                "the inverse of the logarithm of '" + text + "'");
    }
    const udu::Unit simple = simplify(*u);
    require(relation(simple, *u) == udu::Relation::same_dimension,
            "simplify keeps the dimension");
    require(relation(*u, u->base()) == udu::Relation::same_dimension,
            "the base unit is convertible");
    (void)try_converter(*u, u->base());
    auto less = try_combine(*u, *u, udu::Operation::subtract);
    require(less && less->unit == u->difference() && less->right.is_identity(),
            "a unit can be subtracted from itself");
    auto more = try_combine(*u, u->difference(), udu::Operation::add);
    require(more && more->unit == *u, "a unit takes its difference");
    require(bool(try_multiply(u->difference(), u->difference())) ||
                try_multiply(u->difference(), u->difference()).error().code ==
                    udu::Errc::overflow,
            "differences can be multiplied");
    return 0;
}
