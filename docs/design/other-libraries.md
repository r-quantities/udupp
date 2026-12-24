# Design: other libraries

LLNL/units (commit 741d360) was read, compiled and measured, without running its tests. The others were studied through their documentation and code on GitHub, without compiling them.

## 1. Overview

| Library | Runtime units | Extensible base units | Licence | Interest for us |
|---|---|---|---|---|
| [LLNL/units](https://github.com/LLNL/units) | yes | no | BSD-3 | Compact value type, test corpora |
| [Au](https://github.com/aurora-opensource/au) | no | at compile time | Apache-2.0 | **Exact magnitudes** |
| [mp-units](https://github.com/mpusz/mp-units) | no | at compile time | MIT | **Point versus difference, quantity kinds** |
| [rtunits](https://github.com/benbarsdell/rtunits) | yes | – | BSD-3 | Keeps the original unit next to the dimension |
| [PhysUnits-RT](https://github.com/martinmoene/PhysUnits-RT) | yes | no (SI only) | BSL-1.0 | Little: inactive since 2022 |
| nholthaus/units, Boost.Units, bernedom/SI | no | at compile time | MIT / BSL / MIT | They do not solve our problem |
| [pint](https://github.com/hgrecco/pint) (Python) | yes | yes | BSD | **Runtime semantics**: differences, contexts |

None of the C++ libraries reviewed combines arbitrary runtime units, extensible base units, offsets, logarithms and an external database. That is the gap that udunits2 fills, and now udu++.

## 2. LLNL/units

**How it works**: dimensions fit in 32 bits (metre 4 bits, second 4, kilogram 3, candela 2…) and a unit takes 8 or 16 bytes. Multiplying means adding bit fields.

| Operation | LLNL | udunits2 |
|---|---:|---:|
| Multiply | 1.1 ns | 81 ns |
| Convert one value, with existing units | 7.8 ns | 21 ns (create converter) |
| Parse `m` | 19 ns | 450 ns |
| Parse `km/h` | 499 ns | 1350 ns |
| Parse `W m-2 sr-1 nm-1` | 9.4 µs, **and it fails** | 2.3 µs |
| Format | 5–7.6 µs | 0.1–1.2 µs |

**Why it is not a suitable base** (checked):

- Exponents overflow silently: `m^9` → `1/m^7`, `kg^4` → `1/kg^4`.
- Base units are fixed. A custom unit takes one of 1024 slots, and a definition such as "cells" ends up displayed as `1/mL`.
- The parser is heuristic (`units.cpp` has 6496 lines): it retries in lower case, drops trailing "s", splits strings. It accepts a lot, but results are hard to predict: `1/m/s*2` → `m^-1 s^-2`.
- It does not support `lg(re 1 mW)` or `days since …`; dBm → W gives `nan`.
- Output can be surprising: `299792458Pa/[c]`.

**What to adopt**:

- The unit as a small copyable value, with the multiplier kept apart from the dimension.
- **Its test corpora** (`test/files`): strings from UCUM, SI, pint, Google and X12/R20 codes. `test_udunits.cpp` also checks against the udunits2 XML.
- Fuzzing the parser from day one.
- Separate user units for input and output.
- The "commodity" idea (mg of *glucose*) as an optional label; perhaps later.

## 3. Au: exact magnitudes

Each factor is a product of rational powers of primes and π. The factor between two units comes from subtracting exponents, without rounding. The operation then depends on the factor:

- integer → multiply;
- reciprocal of an integer → **divide**;
- other rational → a single floating-point number;
- irrational → the nearest `double`.

This directly solves `ft` versus `0.3048 m` and `mg/L` versus `g/m3`, and makes unit equality exact, without tolerances.

udu++ does the same at run time: only the numbers written in definitions are factorised, which is cheap. See [Representation](representation.md).

## 4. mp-units: semantics

- **Affine space**: point − point = difference; point + difference = point; point + point is an error. udu++ applies it to temperatures, levels and dates.
- **Quantity kinds**: Hz and Bq share a dimension without being interchangeable; so do Gy and Sv, or torque and energy. udu++ does not have them: see [Kinds of dimensionless units](dimensionless.md).

It is a C++20 library that resolves everything at compile time, so we take the model, not the code.

## 5. pint: the runtime reference

- Separate `degC` and `delta_degC`, with an explicit error for ambiguous operations.
- **Contexts**: conversions that only hold under an assumption (wavelength ↔ frequency, mass ↔ moles) and are enabled explicitly. A good answer for `s` ↔ `Hz`.
- Plain-text registry, readable and extensible.
- To avoid: separate registries whose units cannot be mixed, a common source of confusion. This matters when objects are saved and move between sessions.

## 6. Other ideas

- **rtunits** stores the original unit next to its dimensional form, which confirms that having both a symbolic and a canonical layer is viable.
- **UCUM** is a standard with an unambiguous formal grammar, used in healthcare. It could be added as another dialect.

## 7. What was adopted

| Topic | Inspiration | In udu++ |
|---|---|---|
| Unit as a cheap value | LLNL | Pointer to an immutable interned node |
| Dimension | udunits2 | Base units at run time, rational exponents |
| Magnitude | Au | Product of rational powers of primes and constants |
| Temperatures, levels and dates | mp-units, pint | Points and differences |
| s to Hz | pint | An explicit option of the conversion |
| Text as written | rtunits, R `units` | Expression layer in the library |
| Parser | – | Deterministic, with the position of the errors |
