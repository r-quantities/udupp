# Changes

Versions have three numbers, as in [semantic versioning](https://semver.org). The first one changes when existing programs may need changes, the second one when something is added, and the third one for corrections. Before 1.0, the second one does the work of the first, and the third one that of the other two.

A program can also break without an error of the compiler. These changes count as incompatible too:

- a text that is read as another unit, or that is not read any more;
- another value for a unit of the built-in database, even to correct it;
- another canonical text for a unit, because programs store it.

To need a newer compiler counts as something added, never as a correction. The oldest ones are in the [README](README.md#building).

## 0.1.1 (in development)

- New function `with_names()`, the opposite of `with_symbols()`.

## 0.1.0 (2026-12-24)

First version:

- a strict [grammar](docs/grammar.md), with the position of the errors;
- exact magnitudes and rational exponents;
- conversion of values and arrays, also with offsets, dates and logarithms;
- sums, comparisons, products and simplification;
- arrays with one unit per element;
- definitions that are added, changed and removed at run time, from YAML or from the XML of UDUNITS-2;
- a [database](data/DIFFERENCES.md) with the units of UDUNITS-2 and others, reviewed against their sources;
- the program [`udu`](docs/command-line.md);
- a [replacement](docs/udunits2.md) of the library of UDUNITS-2.
