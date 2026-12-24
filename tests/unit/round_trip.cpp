#include "check.hpp"

#include <random>

using namespace test;

TEST("Every spelling and random products can be read back") {
    const udu::System& sys = shared();
    int n = 0, wrong = 0;
    std::vector<std::string> prefixes{""};
    for (const auto& p : sys.prefixes()) {
        prefixes.insert(prefixes.end(), p.names.begin(), p.names.end());
        prefixes.insert(prefixes.end(), p.symbols.begin(), p.symbols.end());
    }
    std::vector<udu::Unit> units;
    for (const auto& e : sys.entries()) {
        std::vector<std::string> ids = e.definition.symbols;
        for (const udu::Name& name : e.definition.names)
            ids.push_back(name.singular);
        for (const std::string& id : ids)
            for (const std::string& p : prefixes)
                if (auto u = sys.try_parse(p + id))
                    units.push_back(*u);
    }
    std::mt19937 random(2);
    auto any = [&] {
        return units[random() % units.size()];
    };
    for (int i = 0; i < 20000; ++i) {
        udu::Unit u = any();
        if (i % 4 > 0) {
            auto a = try_pow(any(),
                             udu::Rational(static_cast<int>(random() % 9) - 4,
                                           1 + static_cast<int>(random() % 3)));
            auto b = a ? try_multiply(u, *a) : a;
            auto c = b ? try_divide(*b, any()) : b;
            if (!c)
                continue;
            u = *c;
        }
        ++n;
        auto again = sys.try_parse(u.str());
        if (!again || !same_expression(*again, u)) {
            if (wrong++ < 5)
                std::cerr << "    does not come back: " << u.str() << '\n';
        }
    }
    CHECK_EQ(wrong, 0);
    CHECK(n > 15000);
}
