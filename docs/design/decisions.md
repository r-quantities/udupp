# Decisions

Fixed by the brief: C++17 (later C++20, see 46), written from scratch, arbitrary units at run time backed by a database, an equivalent command-line tool, and an interface of similar scope that does not copy that of udunits2.

Decisions 1 to 34 are from the design of the library. The rest came up when the R package `units` started to use it; those marked **R** only concern that package.

| # | Topic | Decision |
|---|---|---|
| 1 | Compatibility with udunits2 | Read the udunits2 XML files, but use **our own, more readable main format (YAML-like)**. Equivalent command-line tool from the start. A compatible `udunits2.h` comes second and must not constrain the design |
| 2 | Grammar | **Stricter than udunits2.** First, analyse its parser in depth and document every case where we diverge; that document drives a much more robust parser |
| 3 | Symbolic layer and simplification | **In the library** |
| 4 | `symbolic_units` in R (**R**) | Does not constrain the design. Reading or building it by hand is something to fix in the affected packages; at most it is kept during a transition |
| 5 | Language | All documents, documentation, comments and code are written in English. The library name is in English too |
| 6 | Name | **udu++**. Written `udupp` where `++` is not allowed (package, repository); namespace `udu`, command `udu` (fallback `udupp` if the command name is taken) |
| 7 | Grammar rules | Uniform rules without special cases. Products and divisions left to right (`J/kg K` is J·K/kg), but a number that divides takes the next factor with it (`ml/min/1.73 m^2` is ml/min/(1.73 m²)) unless `ParseOptions::strict` is set; every prefix applies to every unit, to names and symbols alike (`kph` is kilophot, `mbar` and `kmeter` are valid); an identifier is one token without spaces |
| 8 | Exponents | Exact rationals, not floating point. `m^2.5` equals `m^(5/2)`; adjacent exponents (`m2`) are integers only |
| 9 | Representation | Dimension, magnitude and expression share one structure: a sorted list of (base, rational exponent), with primes and π as magnitude bases. Every magnitude is exact |
| 10 | Unit equality | `==` means equivalent (`N m == J`); `same_expression()` compares how units are written |
| 11 | Lifetime and threads | Unit nodes are immutable and live as long as their system. Everything is thread-safe; only creating units takes a lock |
| 12 | Encoding | UTF-8 only, for input and output. No Latin-1 or other encodings; invalid UTF-8 is an error. ASCII-only output (`um`, `m^2`) is a formatting style, not an encoding. No Unicode normalisation: the database lists the variants (`µ`/`μ`, both ohm signs), as udunits2 already does |
| 13 | Offset units | Each unit with an offset has a companion difference unit (e.g. `delta_degC`). Point − point = difference, point ± difference = point, point + point is an error. Inside a product (`W/degC`) the unit means the difference |
| 14 | Reciprocal conversions | Error by default. Allowed only through an explicit conversion option; never implied by addition or comparison. The convertibility query tells "same dimension" and "reciprocal" apart |
| 15 | Angles | **For now**, radian is dimensionless, as in udunits2: convertible to 1. It is still stored as a base unit flagged dimensionless, so that a stricter mode can be added later without changing the representation |
| 16 | Database syntax | A subset of YAML in which every scalar is text, with our own small reader and no dependency. See [Database](database.md) |
| 17 | Database contents | Our own database, derived from udunits2 and corrected (2022 prefixes, 2019 SI constants, missing units), with a documented list of differences |
| 18 | Database location | Embedded in the library, so that nothing has to be found or read when it starts. Files can be loaded instead of it or on top of it |
| 19 | Redefinition | What can be read already keeps its meaning. Defining it again with the same meaning has no effect; with another one, it is an error unless the record says `override: yes`. The rule is the same for files and for the user |
| 20 | Logarithmic units | Same model as offset units. A referenced unit (`dBm`) is a level and `dB` is a difference: level − level = difference, level ± difference = level, level + level is an error. Products accept differences (`dB/m`) but not levels (`dBm/Hz`) |
| 21 | Calendars | Mixed Julian/Gregorian by default, as in udunits2 and CF `standard`; proleptic Gregorian on request. Climate-model calendars are left out for now, without ruling them out |
| 22 | Date syntax | After `since`: full `YYYY-MM-DD`, optional time and zone. Packed, truncated and non-existent dates are errors. `months since` keeps the mean month |
| 23 | Errors | One core without exceptions: `try_` functions return `Result<T>`, the short versions throw. See [Interface](interface.md) |
| 24 | Build | Compiled library with few public headers, suitable for linking or for bundling in the R package |
| 25 | Mixed units | In the library, as functions over arrays (values, integer ids, list of distinct units), without a container type |
| 26 | R objects (**R**) | R objects refer to library units and delegate every operation. No string processing or repeated parsing in R; `symbolic_units` disappears. Objects store the canonical text of the unit, and the cache of the library gives the `Unit` without parsing it again (a table of the package by the address of the string was removed, see 41). See [Bindings](bindings.md) |
| 27 | Sums with offset units | A unit without offset, kelvin included, is always a difference in sums and subtractions: 20 degC − 283.15 K is −263.15 degC. Comparisons and conversions treat it as a temperature |
| 28 | Identifiers with final digits | Allowed (`CO2`, `PM10`), unless the text before the digits is already a unit: `N2` is N² and cannot be defined. The exponent goes after `^` or a sign: `CO2^2`, `CO2-1` |
| 29 | Code style | Google style with 4 spaces of indentation and at most 80 columns, also in the database; the body of `if`, `for` and `while` always on its own line. Applied by `.clang-format` |
| 30 | Numbers and levels | A number may multiply a level in the text of a unit (`0.1 lg(re 1 mW)`); `try_multiply()` always rejects levels |
| 31 | Text of dates | Dates are instants: the canonical text is in UTC and in the standard calendar, and the zone as written is not kept |
| 32 | Zone without time | A zone may follow a date without time (`1970-01-01 UTC`) |
| 33 | Dates and time | A unit with a date only converts to another with a date, never to plain time |
| 34 | Levels in R (**R**) | Errors, as in the library: a number times a level (`2 * x` in dBm), the ratio of two levels (`log(x)/log(y)`) and nested logarithms. The message gives the alternatives: add a gain in dB, or convert to the quantity |
| 35 | Hidden definitions | A system keeps every definition, at most one for each identifier and origin (built-in, each file, user). Removing one uncovers the one that it hid, without reading any file again |
| 36 | What can be removed | Only what was installed. Units of the built-in database and of files can be overridden, not removed |
| 37 | Changes from C++ | `try_load()`, `install()`, `remove()` and `installed()`, each all or nothing. There is no `Transaction` class: only tests used it, `commit()` could be forgotten, and mixing definitions with removals raised questions of order. It can be added later without breaking anything. The price: definitions and removals cannot go in one step, and prefixes are only defined through a file or its text |
| 38 | Reading `1/2 m` | 1/(2 m), by the rule of decision 7, with no exception for fractions of numbers. `(1/2) m` or the strict mode give 0.5 m. Canonical texts read the same in both modes. The XML of udunits2 is always read strictly |
| 39 | Work left to the library | What other bindings would need too belongs in the library, not in the R package: names to symbols, named units, units of `log()` and `exp()`, conversion between mixed vectors, lists of units without repetitions, numerator and denominator, powers with any `double` |
| 40 | Rcpp (**R**) | The R package uses the classes of Rcpp instead of the C API of R, even if a little slower. Its own helpers for text stay, because Rcpp does not convert encodings |
| 41 | Caches in R (**R**) | The package has no cache of parsed texts: seen from R, it saved less than 10% |
| 42 | Names of R functions (**R**) | `load_units_db()`, `valid_units()` and `valid_prefixes()`. The old ones, with udunits or XML in the name, are deprecated and keep their arguments |
| 43 | One way to do each thing | What no client used, or could be done in another way, was removed from the interface before publishing it: the factor of a simplification, the dimension and the reference of a unit, the conversion of a `double` to a fraction, and a separator for numbers. See [Interface](interface.md) |
| 44 | C interface of udunits2 | An optional library with the name, the symbols and the formats of the original one, so that programs work without being compiled again. Old forms of dates are translated there, and the grammar stays strict. What the original misreads is an error, never another value. The headers and the tests are those of its last release, 2.2.28, without changes. The units that a program defines are in tables of this layer, so the rules of the library do not change |
| 45 | Version | Written only in `udu.hpp`, from where CMake reads it, so that projects that copy the sources have it too. A change in how a text is read, in the value of a unit or in the canonical text counts as incompatible, because it changes results without an error |
| 46 | C++20 | It replaces the C++17 of the brief before the first version, because `std::span` instead of a class of our own is a change of the interface. Only what GCC 10 and libc++ 11 have: the second one is close to that of the macOS 11 SDK, with which CRAN still builds packages (**R**). The rest (`std::format`, algorithms of `std::ranges`, search of a `std::string_view` in an unordered container) is internal and can come later. There is no code that depends on the compiler: that search saved a few nanoseconds in long texts only |
| 47 | Contents of the database | Reviewed before the first version, with exact definitions and the current SI. See [Database](database.md#5-contents) |
| 48 | `mph`, `kph`, `kWh` | The first two stay as a milliphot and a kilophot: there are no special cases, and changing them later is incompatible. `Wh` and `Ah` are units, so that `kWh` and `mAh` work with the usual rules |
| 49 | Shared library | It exports only what `udu.hpp` declares, marked with `UDUPP_API`, so that programs cannot depend on the inner parts. The library of udunits2, which needs them, contains its own copy |
| 50 | Category of a unit | An optional level of the database, above the units, whose name the library does not interpret. UDUNITS-2 has it in the name of each file (`base`, `derived`, `accepted`, `common`), and programs use it. A key in each unit would repeat `common` 224 times. In YAML, a list may have the indentation of its key, so the units are written in the same way with and without categories |
