# udu++: Parsing, conversion and arithmetic of units of measurement in C++
<!--! @mainpage Overview -->

udu++ is a C++20 library, with a command-line program, that reads units of measurement from text, operates with them and converts values between them. Units are defined at run time, in a database that programs can extend, so they can come from a file or from a user.

It is a modern replacement for [UDUNITS-2](https://github.com/Unidata/UDUNITS-2), whose units it keeps, with [reviewed values](data/DIFFERENCES.md). That library reads some texts as something else without a warning (`m^2.5` is 5 m²) and forgets how units were written. udu++ follows a strict grammar, where a text means what it says or is an error, keeps `km/h` as `km/h`, and does exact arithmetic with the definitions. Existing programs can use it too, through the same C interface.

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

At <https://r-quantities.github.io/udupp/>, that of the last release, and at <https://r-quantities.github.io/udupp/dev/>, that of the main branch. It has the reference of the interface and these pages:

- [Guide](docs/guide.md): the library by example
- [Grammar](docs/grammar.md): how the text of a unit is read
- [Database files](docs/database.md): how to write units in a file
- [Command line](docs/command-line.md): the program `udu`
- [Replacing udunits2](docs/udunits2.md): its C interface, over udu++
- [Performance](docs/performance.md): comparison with udunits2
- [Design](docs/design/index.md): what was decided, and why

## Building

A compiler of C++20 and [CMake](https://cmake.org) 3.16 or later are needed (3.20 for the command that runs the tests). Python 3 is optional, to test the examples of the documentation.

The oldest compilers that are tested are GCC 10, and Clang 14 with libc++ 11. Only what they support of C++20 is used, so `std::format`, the algorithms of `std::ranges` and the search of a `std::string_view` in an unordered container have to wait. In libc++ 14, a `std::span` cannot be made from a container: give it the pointer and the size.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

The program is `build/udu`. To install it with the library, its header and the database:

```
cmake --install build --prefix /opt/udupp
```

Another project can then use the library with CMake. If the prefix is not a standard one, it goes in `CMAKE_PREFIX_PATH`:

```
find_package(udupp REQUIRED)
target_link_libraries(program PRIVATE udupp::udupp)
```

`find_package(udupp 0.1 REQUIRED)` also checks that the version is compatible with 0.1.

A copy of the source inside the other project works in the same way, instead of `find_package()`. Only what is used is compiled and installed, without the tests:

```
add_subdirectory(udupp EXCLUDE_FROM_ALL)
target_link_libraries(program PRIVATE udupp::udupp)
```

Without CMake, [pkg-config](https://www.freedesktop.org/wiki/Software/pkg-config/) gives the options for the compiler. If the prefix is not a standard one, its `lib/pkgconfig` (or `lib64/pkgconfig`) goes in `PKG_CONFIG_PATH`:

```
c++ -std=c++20 program.cpp $(pkg-config --cflags --libs udupp)
```

`pkg-config --variable=database udupp` is the path of the built-in database, as a file.

### Options

They are given to the first command, for example `cmake -S . -B build -DUDUPP_WARNINGS=ON`:

| Option | Effect |
|---|---|
| `BUILD_SHARED_LIBS=ON` | A shared library, which exports only what the header declares |
| `UDUPP_UDUNITS2=ON` | Builds a [replacement](docs/udunits2.md) of the library of UDUNITS-2 too |
| `UDUPP_TESTS=OFF` | Does not build the tests, as when another project includes this one |
| `UDUPP_WARNINGS=ON` | Strict warnings |
| `UDUPP_SANITIZE=address,undefined` | Sanitizers, also `thread` |
| `UDUPP_FUZZ=ON` | Builds the fuzzer, `build/fuzz_parse`. Needs Clang |
| `UDUPP_BENCH=ON` | Adds the target `benchmark`, which [measures the speed](docs/performance.md#measuring-again). Needs udunits2 |

### Documentation pages

With [Doxygen](https://www.doxygen.nl) 1.18 or later installed before the first command, there is a target that generates the pages of the web in `build/docs/html`. The reference comes from the comments in [udu.hpp](include/udu/udu.hpp).

```
cmake --build build --target docs
```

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
| `tests` | Tests of the program and of the examples in the documentation, and a fuzzer, which starts from `tests/seeds` |
| `bench/bench.cpp` | Comparison of [speed](docs/performance.md); needs udunits2 |

## Development

Each file of `tests/unit` is a test with its name. To run only that of `dates.cpp`:

```
ctest --test-dir build -R dates
```

The code follows the Google style with 4 spaces of indentation and at most 80 columns, and the body of `if`, `for` and `while` is always on its own line. `clang-format -i` with the `.clang-format` of this directory applies it.

### Versions

The version is written only in [udu.hpp](include/udu/udu.hpp), and `udu::version()` and `udu --version` tell it. It ends in `-dev` between two releases. The [changes](CHANGELOG.md) say what each number means.

To publish a version:

1. In `udu.hpp`, set the number and leave `UDUPP_VERSION_SUFFIX` empty. In `CHANGELOG.md`, write the date in the title of its section: `## 1.2.3 (2030-12-31)`.
2. When that is in the main branch and the workflow `macos` has passed, which the release does not wait for, push its tag: `git tag v1.2.3 && git push origin v1.2.3`. A workflow checks that the three agree, runs the tests and creates the release with the section of the changes.
3. In `udu.hpp`, set the next number with the suffix `-dev`, and in `CHANGELOG.md` add its section: `## 1.2.4 (in development)`.

### Files of UDUNITS-2

The headers of `compat/include` and `testUnits.c` are those of UDUNITS-2 2.2.28, without changes. They are never edited: `tools/update-udunits2.sh <tag>` clones UDUNITS-2 in `compat/UDUNITS-2`, copies the files of that release, and lists the functions, the tests and the changes in the database that have to be reviewed by hand.

## License

<a href="LICENSE">MIT</a>, except for the files from other projects, listed in <a href="COPYRIGHT">COPYRIGHT</a>. One of them is the built-in database, which derives from that of UDUNITS-2, so whoever distributes a compiled udu++ must include both files.
