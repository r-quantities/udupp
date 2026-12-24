#!/usr/bin/env python3
"""Turns the C++ examples of the documentation into a program that checks them.

Usage: doc_examples.py <output.cpp> <file.md>...

The blocks of a file share their variables. A line such as

    expression;  // -> value

checks that the text of the expression is the value. The blocks of YAML are
loaded as a database.
"""
import json
import re
import sys

PRELUDE = r"""// Written by doc_examples.py.
#include <udu/udu.hpp>

#include <cstdio>
#include <string>
#include <vector>

static std::string show(double x) {
    char text[40];
    std::snprintf(text, sizeof text, "%.15g", x);
    return text;
}
static std::string show(bool x) { return x ? "true" : "false"; }
static std::string show(int x) { return std::to_string(x); }
static std::string show(std::size_t x) { return std::to_string(x); }
static std::string show(const std::string& x) { return x; }

static int failed = 0;

template <class T>
static void check(const T& got, const std::string& expected,
                  const char* where) {
    if (show(got) == expected)
        return;
    std::printf("%s: got '%s', expected '%s'\n", where, show(got).c_str(),
                expected.c_str());
    ++failed;
}
"""


def main(output, files):
    program, calls, checks = [PRELUDE], [], 0
    for number, path in enumerate(files):
        program.append(f"\nstatic void file_{number}() {{")
        calls.append(f"    file_{number}();")
        inside = yaml = False
        with open(path, encoding="utf-8") as lines:
            for i, line in enumerate(lines, 1):
                line = line.rstrip("\n")
                if line.startswith("```"):
                    if yaml:
                        program.append(')", "example");')
                    inside, yaml = line == "```cpp", line == "```yaml"
                    if yaml:
                        checks += 1
                        program.append('    udu::System::empty().load(R"(')
                    continue
                if yaml:
                    program.append(line)
                    continue
                if not inside or line.startswith("#include"):
                    continue
                found = re.fullmatch(r"(\s*)(.*);\s*// -> (.*)", line)
                if found:
                    checks += 1
                    where = json.dumps(f"{path}:{i}", ensure_ascii=False)
                    value = json.dumps(found[3], ensure_ascii=False)
                    line = f"    check({found[2]}, {value}, {where});"
                program.append(line)
        program.append("}")
    program.append("\nint main() {\n" + "\n".join(calls))
    program.append(f'    std::printf("{checks} examples, %d failures\\n", '
                   "failed);\n    return failed != 0;\n}")
    with open(output, "w", encoding="utf-8") as out:
        out.write("\n".join(program) + "\n")


main(sys.argv[1], sys.argv[2:])
