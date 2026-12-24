# Validation

What was checked during the design, and how fast the result is. The tests that remain in the repository are run by `ctest`; the comparisons with udunits2 were programs of a single use. The reference is its development branch (38bd5bd), with the same XML loaded in both, except where the answers changed with the [review of the database](database.md#5-contents), which came later.

## 1. Against udunits2

| Check | Result |
|---|---|
| 494 identifiers, 19,894 with prefix and 22,472 random expressions | No difference above 1.4e-15 |
| 20,324 conversions of logarithmic units | Same outcome; largest relative difference 9e-13 |
| 30,000 conversions between dates | All within 0.001 ms |
| 441 difficult inputs (`tests/unit/cases.tsv`) | All give the agreed result |

Differences that remain:

- Extreme prefixes on units with offset (`ydegree_Celsius`) are errors in udu++: the offset does not fit in a fraction of 64-bit integers.
- Products of a level and a dimensionless unit (`BV/rad`) are errors in udu++.
- 1000 `B` to `ln(re 1)` overflows in udunits2, which goes through 10^1000.
- Units that should have no plural have one in udunits2, because of a bug.

## 2. Against exact arithmetic

| Check | Result |
|---|---|
| 3,927 conversions, against fractions | All give the nearest `double`; 216 more with π are within 1 ulp |
| 50,000 proleptic dates, against Python | All equal, including the 913 that do not exist |
| Every day from 1400 to 2199 | One day after the previous one; the text comes back |
| 20,000 random units | Their text is read as the same expression |

## 3. Robustness

- The [C interface of udunits2](../udunits2.md) passes the tests of udunits2 2.2.28 without exceptions (37 tests, 864 checks). It was also compared with the original library by programs compiled once and run with both. With the values of udunits2, before the review of the database, all its identifiers and definitions (848 texts) were written equally in the 12 formats, except two that are different on purpose, and none of the 441 cases of the grammar was accepted by both with a different meaning. 50,000 dates are encoded and decoded equally from the year -4712. The R package RNetCDF and the program `udunits2` work with it. So does the version of the R package `units` that uses udunits2 (1.1-0): of about 1000 checks, three give another result, because of the documented differences with logarithms and rounding.
- The tests are clean with the sanitizers of addresses, undefined behaviour and threads.
- The fuzzer (`UDUPP_FUZZ`) reads units and databases, and checks that what is accepted can be written and read back. Over a million inputs in total; the bugs that it found are fixed.
- GCC and Clang on Linux, also with the oldest versions that are supported: GCC 10, and Clang 14 with libc++ 11. Each change is also tested on macOS and on Windows, with Visual Studio and with MinGW-w64.

## 4. Speed

The figures are in [Performance](../performance.md), and `bench/bench.cpp` measures them again.

udu++ is slower where it was decided to pay for something: reading some new texts, because magnitudes are exact and the unit is stored, the products that are too many to be remembered, and the conversions that divide or use `log10` to give the closest result. Everything that is repeated is faster, and that is what programs do.
