#include "check.hpp"

#include <atomic>
#include <thread>

using namespace test;

TEST("Read, operate and define at the same time") {
    udu::System sys;
    const char* texts[] = {"km/h",   "degC",     "W/(m2 K)", "J/kg",
                           "lbf ft", "1/3 mile", "ug/m3",    "W/degF"};
    std::vector<std::vector<udu::Unit>> seen(8);
    std::atomic<int> bad{0};
    std::vector<std::thread> pool;
    for (std::size_t t = 0; t < seen.size(); ++t)
        pool.emplace_back([&, t] {
            for (int i = 0; i < 2000; ++i) {
                std::string s =
                    i % 2 ? texts[(static_cast<std::size_t>(i) + t) % 8]
                          : std::to_string(1 + i % 97) + " m";
                udu::Unit u = sys.parse(s), v = sys.parse(texts[i % 8]);
                auto p = try_multiply(u, v);
                if (!p || !same_expression(*try_multiply(v, u), *p) ||
                    !try_converter(u, u.base()))
                    ++bad;
                if (t == 0 && i % 100 == 0) {
                    udu::Definition d;
                    d.symbols = {"unit_" + std::string(1, static_cast<char>(
                                                              'a' + i / 100))};
                    d.def = "2 m";
                    if (!sys.try_install(d))
                        ++bad;
                }
            }
            for (const char* s : texts)
                seen[t].push_back(sys.parse(s));
        });
    for (auto& t : pool)
        t.join();
    CHECK_EQ(bad.load(), 0);
    for (const auto& s : seen)
        for (std::size_t i = 0; i < s.size(); ++i)
            CHECK(same_expression(s[i], seen[0][i]));
}
