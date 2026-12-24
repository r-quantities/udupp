# Design: grammar

Code analysed: `lib/scanner.l`, `lib/parser.y`, `lib/prefix.c` and `GRAMMAR.md`, HEAD 38bd5bd. Every input quoted here was run through both 2.2.28 and HEAD (UTF-8 encoding); results are the same in both unless noted.

This document explains the differences with udunits2. The complete rules are in the [reference of the grammar](../grammar.md). `tests/unit/cases.tsv` has 441 inputs with the result of both versions of udunits2 and the one agreed for udu++; it is one of the tests of the library.

## 1. Conclusions

1. Most misreadings have one cause: **the scanner splits text without looking at what precedes it**, and juxtaposition means "multiply". Whatever is left over becomes one more factor: `m^2.5` is `m^2` times `.5`.
2. **Spaces change the meaning silently**: `m-2` is m⁻², but `m -2` is −2 m. So `W m -2 K -1` reads as 2 W·m·K.
3. **The strictness is misplaced**: `m * s`, `( m )` and `m × s` are errors, while `1 234 m` is accepted as 234 m.
4. **A stricter grammar does not conflict with the database.** A prototype read all the 269 definitions of udunits2 with the same meaning.
5. HEAD has **a hang that 2.2.28 does not have**: `nano`, `info`, `nan5`, `inf2`.

## 2. How it works

Text → flex scanner with five states → bison grammar → identifier lookup → unit algebra.

| Stage | Behaviour | Consequence |
|---|---|---|
| Scanner | Longest match; on ties, the first rule wins | Tokens depend on accidental lengths (`info` hangs, `nanometer` works) |
| Scanner state `ID_SEEN` | After an identifier, decimals are not recognised | `m.2` is `m * 2`, not `m * 0.2` |
| Scanner, final rule | An unknown byte is returned as a `char` token | Bytes ≥ 0x80 become negative numbers, which the parser takes as **end of input** |
| Scanner, newline | No rule matches it, so flex copies it to **standard output** | `ut_parse("m\ns")` prints a newline |
| Grammar | Left-to-right products and divisions, same precedence | `J/kg K` is J·K/kg |
| Grammar | "Is this a time unit?" is a global that switches the date scanner | `s @ 5` is a date, `K @ 5` an offset, `s @ 5.0` an offset |
| Identifiers | At each step: name, symbol, name prefix, symbol prefix | Mixed and stacked prefixes (`kilom`, `kilokilometer`) |
| Prefix trie | Takes the longest prefix and never backtracks | `dam` works only because `da` + `m` is the intended reading |

The time check asks whether the unit is *convertible* to second, and reciprocals are convertible. Hence `Hz since 1970-01-01` is accepted.

## 3. Catalogue of problem inputs

### 3.1 Exponents

| Input | udunits2 | udu++ |
|---|---|---|
| `m^2.5` | 5 m² | m^(5/2) |
| `m^-0.5` | 5 | m^(−1/2) |
| `m2.5` | 0.5 m² | error |
| `m-2.5` | 0.5 m⁻² | error |
| `m^1/2`, `m-1/2` | 0.5 m, 0.5 m⁻¹ | same: `^` binds tighter than `/` |
| `m^(1/2)`, `m^(-2)` | error | accept |
| `m--2` | −2 m | error |
| `m+2` | m² | error |
| `m -2`, `kg m -2` | −2 m, −2 kg·m | error, suggest `m-2` |
| `m^99999999999999999999` | m⁻¹ in 2.2.28; error in HEAD | error |

### 3.2 Numbers

| Input | udunits2 | udu++ |
|---|---|---|
| `10-3 m` | 0.001 m | error, suggest `10^-3 m` or `1e-3 m` |
| `2-3` | 0.125 | error |
| `2 3`, `1 234 m` | 6, **234 m** | error |
| `m.2` | 2 m | error |
| `1.5.2 m`, `1e3.5 m` | 0.3 m, 500 m | error |
| `5e`, `5e m` | 5 elementary charges | error; `5 e` is valid |

### 3.3 Division

Decided: products and divisions have the same precedence and are read left to right, with one rule for numbers: a number that divides takes the next factor with it, whatever the separator. This is how people read `ml/min/1.73 m^2`. With `ParseOptions::strict`, numbers are like any other factor, as in udunits2.

`str()` writes texts that have a single reading, so that they can be stored: `(1/3) lg(re W)`, not `1/3 lg(re W)`.

| Input | udunits2 | udu++ |
|---|---|---|
| `J/kg K`, `W/m2 K`, `J/kg.K` | J·K/kg, W·K/m², J·K/kg | same |
| `1/2 m` | 0.5 m | 1/(2 m); 0.5 m if strict, or as `(1/2) m` |
| `ml/min/1.73 m^2`, `ml/min/1.73*m^2` | (ml/min/1.73) m² | ml/min/(1.73 m²); the same as udunits2 if strict |
| `W/m^2/K`, `kg/m/s` | left to right | same |
| `/s`, `per s` | error | same: a division needs a left operand |

### 3.4 Identifiers and prefixes

Decided: an identifier is a single token without spaces, every prefix applies to every unit, and there are no special cases for well-known abbreviations.

| Input | udunits2 | udu++ |
|---|---|---|
| `kph`, `mph` | kilophot, milliphot | same |
| `pa`, `mmin`, `kkg` | pico-are, milliminute, 1000 kg | same |
| `degree Celsius` | degree of arc × Celsius | same syntax; inside a product, the offset unit means the difference |
| `degrees C`, `° C` | degree of arc × coulomb | same |
| `kilom`, `microm`, `megag`, `exam` | km, µm, Mg, 10¹⁸ m | same |
| `kilokilometer` | 10⁶ m | error: more than one prefix |

### 3.5 Characters and trailing text

| Input | udunits2 | udu++ |
|---|---|---|
| `W m²` in Latin-1, parsed as UTF-8 | **W·m** | error: invalid UTF-8 at byte 3 |
| `m` followed by byte 0xFF | m | error |
| `m)` | m in 2.2.28; error in HEAD | error |
| `m×s`, `m⋅s`, `m÷s`, `m−2` (U+2212) | error | accept |
| `m * s`, `( m )`, leading or trailing spaces | error | accept |
| `m⁻²` | error in 2.2.28; accepted in HEAD | accept |

The Latin-1 case matters in practice: the exponent disappears and nothing is reported.

### 3.6 Offsets and dates

| Input | udunits2 | udu++ |
|---|---|---|
| `s @ 5` / `s @ 5.0` | date in year 5 / offset of 5 | error in both cases |
| `K from 273.15`, also `ref`, `after`, `since` | offset | error: only `@` for offsets |
| `days ref 1970-01-01`, also `after`, `@` | date | error: only `since` for dates |
| `Hz since 1970-01-01` | accepted | error: not a time unit |
| `(K @ 273.15) m` | K·m, offset dropped | error: offsets only at the top level |
| `days since 1970-13-01` | 1 Jan 1970, 04:00 in 2.2.28; error in HEAD | error |
| `days since 01-01-1970` | 19 Jan of year 1 in 2.2.28; error in HEAD | error |
| `days since 1970-01-01 123` | 12:03 | error: the time needs `HH:MM` |
| `days since 1970`, `days since 19700101` | date | error: write the full date with hyphens |
| `days since 1970-02-30`, `days since 1582-10-10`, year 0 | moved to a nearby date | error: the date does not exist in the calendar |
| `months since 1970-01-01` | mean month, 30.44 days | same |

Decided: after `since`, a full date `YYYY-MM-DD` (month and day may omit the leading zero, the year has at least four digits), optionally followed by a time, a zone (`Z`, `UTC`, `GMT` or a signed offset) or both.

## 4. Principles of the grammar

Uniform rules, read with ordinary mathematical precedence, without special cases for individual units or spellings. As for the implementation:

- Recursive descent written by hand over a `string_view`, without global state and with a limit of nesting.
- Reading a word depends on the database only for its final digits (rule I4), and no definition changes how an existing text is read.
- Errors carry a code, the position, the text and, where possible, another spelling.
- An exact unit always wins over a prefix and a unit. The ambiguities are properties of the database, and are reported by `udu -r`, not when reading.
- Compatibility with the misreadings of udunits2, if ever needed, should be a separate grammar and not options spread through this one.

### Effect on the 441 cases

| Outcome | Cases |
|---|---:|
| Accepted by both, same meaning | 203 |
| Rejected (or hang) in HEAD, rejected in udu++ too | 143 |
| Accepted by HEAD, rejected in udu++ | 64 |
| Rejected by HEAD, accepted in udu++ | 27 |
| Accepted by both, different meaning | 4 |

These cases were chosen to be difficult, so the proportions say nothing about real data.

## 5. Why `m^2.5` must not be 5 m²

It is wrong for a reason that does not depend on whether fractional powers are useful. In udunits2, `.` is both the decimal point and a product sign. After a unit symbol the scanner only considers the second, so `m^2.5` becomes `m^2 . 5`. In standard notation `2.5` is one number, as it is everywhere else in the same grammar (`2.5 m`). The only defensible outcomes are m^(5/2) or an error.

Fractional powers of units are in real use:

| Quantity | Unit |
|---|---|
| Noise spectral density | V/Hz^(1/2) |
| Fracture toughness | MPa·m^(1/2) |
| Angular random walk (gyroscopes) | °/h^(1/2) |
| Thermal effusivity | W·s^(1/2)/(m²·K) |
| Sorptivity (soils) | m/s^(1/2) |
| Manning roughness coefficient | s/m^(1/3) |
| Gaussian CGS charge | g^(1/2)·cm^(3/2)/s |
| Coefficients of fitted power laws, y = a·x^b | [y]/[x]^b with any b, e.g. 0.75 or 2.53 |

They also appear in intermediate results: `sqrt(x)` followed by a square should return to the original unit.

**Decided**: exponents are exact rationals (numerator/denominator), not floating point, so that (m^(1/3))³ is exactly m. Consequences:

- An exponent that comes as a `double` is accepted if it is a fraction with a small denominator, and otherwise it is an error: 2.53 is 253/100, and 0.7512345 must be rounded by the user.
- Scales may be irrational: km^(1/2) is √1000 m^(1/2). Magnitudes have rational powers too, so they are still exact.
- Units with an offset or a logarithm have no powers.
- An exponent whose numerator or denominator overflows is an error.
