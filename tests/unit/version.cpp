#include "check.hpp"

TEST("The version of the library is that of the header") {
    const int parts[] = {UDUPP_VERSION / 10000, UDUPP_VERSION / 100 % 100,
                         UDUPP_VERSION % 100};
    std::string text;
    for (int part : parts)
        text += (text.empty() ? "" : ".") + std::to_string(part);
    CHECK_EQ(udu::version(), text + UDUPP_VERSION_SUFFIX);
}
