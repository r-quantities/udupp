# udu++
<!--! @mainpage Overview -->

Units of measurement at run time, in C++17. A replacement for UDUNITS-2.

```cpp
#include <udu/udu.hpp>

udu::System sys;                                     // built-in database
udu::Unit speed = sys.parse("km") / sys.parse("h");
speed.str();                                         // -> km/h
converter(speed, sys.parse("m/s"))(36);              // -> 10
converter(sys.parse("degF"), sys.parse("degC"))(212);  // -> 100
```

```
$ udu -H "20 degC" -W degF
    20 degC = 68 degF
    x/degF = 1.8*(x/degC) + 32
```

- **Strict grammar**, with the position of the errors and suggestions.
- **Exact** magnitudes and rational exponents: `ft` is 0.3048 m, and the square root of a metre is a unit.
- Temperatures (`degC`), logarithmic units (`dBm`, `dB`) and dates (`days since 2000-01-01`), with the same rules for the three.
- Conversions, sums and comparisons, for arrays with one unit or with one unit per element.
- Definitions that can be listed, added, overridden and removed at run time, from a readable format or from the XML of UDUNITS-2.
- No dependencies and no global state. Safe to use from several threads.

## Documentation

At <https://r-quantities.github.io/udupp/>, with these pages and the reference of the interface:

- [Guide](docs/guide.md): the library by example
- [Grammar](docs/grammar.md): how the text of a unit is read
- [Database files](docs/database.md): how to write units in a file
- [Command line](docs/command-line.md): the program `udu`
- [Replacing udunits2](docs/udunits2.md): its C interface, over udu++
- [Performance](docs/performance.md): comparison with udunits2
- [Design](docs/design/index.md): what was decided, and why

The reference comes from the comments in [udu.hpp](include/udu/udu.hpp). To generate it all with [Doxygen](https://www.doxygen.nl):

```
cmake --build build --target docs    # in build/docs/html
```

## Building

```
cmake -S . -B build && cmake --build build && ctest --test-dir build
```

`cmake --install build` installs the library, its header, the program and the database. In another project, `find_package(udupp)` defines the target `udupp::udupp`.

Each file of `tests/unit` is a test of CTest with its name: `ctest -R dates` or `udupp_tests dates` run only that one.

Options: `UDUPP_UDUNITS2` (a [replacement](docs/udunits2.md) of the library of UDUNITS-2), `UDUPP_WARNINGS`, `UDUPP_SANITIZE=address,undefined` (or `thread`), `UDUPP_FUZZ` (Clang) and `UDUPP_BENCH` (needs udunits2).

## Source

| File | Contents |
|---|---|
| `include/udu/udu.hpp` | Public interface |
| `src/exact` | Rationals, products of prime powers, correctly rounded `double` |
| `src/core` | Interned units and their algebra |
| `src/parser`, `src/calendar` | Grammar, dates |
| `src/registry` | Identifiers, prefixes, definitions |
| `src/database` | Readers of YAML and XML |
| `src/units`, `src/convert`, `src/system` | Public classes |
| `src/mixed` | Arrays with one unit per element |
| `compat` | The C interface of UDUNITS-2: its headers and our implementation |
| `data/units.yaml` | Built-in database; see its [differences](data/DIFFERENCES.md) with that of UDUNITS-2 |
| `tests/unit` | Tests of the library: a file for each topic, and 441 cases of the grammar with the answers of udunits2 |
| `tests/compat` | Tests of `compat`: `testUnits.c`, of UDUNITS-2 itself, which needs CUnit, and `udunits2.c`, for the rest, which is also run with the original library if it is installed |
| `tests` | Tests of the program and of the examples in the documentation, and a fuzzer |
| `bench/bench.cpp` | Comparison of [speed](docs/performance.md); needs udunits2 |

The code follows the Google style with 4 spaces of indentation and at most 80 columns, and the body of `if`, `for` and `while` is always on its own line. `clang-format -i` with the `.clang-format` of this directory applies it.

The headers of `compat/include` and `testUnits.c` are those of UDUNITS-2 2.2.28, without changes. They are never edited: `tools/update-udunits2.sh <tag>` clones UDUNITS-2 in `compat/UDUNITS-2`, copies the files of that release, and lists the functions, the tests and the changes in the database that have to be reviewed by hand.

## License

<a href="LICENSE">MIT</a>, except for the files from other projects, listed in <a href="COPYRIGHT">COPYRIGHT</a>. One of them is the built-in database, which derives from that of UDUNITS-2, so whoever distributes a compiled udu++ must include both files.
