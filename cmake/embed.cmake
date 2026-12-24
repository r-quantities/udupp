# Writes INPUT as a C++ byte array. A string literal would exceed the limit of
# some compilers.
file(READ "${INPUT}" hex HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${hex}")
string(REPEAT "0x..," 16 row)
string(REGEX REPLACE "(${row})" "\\1\n" bytes "${bytes}")
file(WRITE "${OUTPUT}" "// Generated from units.yaml. Do not edit.
#include \"registry.hpp\"

namespace udu::detail {
static const unsigned char bytes[] = {
${bytes}};
std::string_view builtin_database() {
    return {reinterpret_cast<const char*>(bytes), sizeof bytes};
}
}  // namespace udu::detail
")
