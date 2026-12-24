# Design: why a new library

udunits2 was studied in its version 2.2.28 and in its development branch (38bd5bd), and the R package `units`, one of its users, in the version before the change (5d548c8). Inputs marked as checked were run through both versions of udunits2.

## 1. What udunits2 does well

1. **Units at run time with extensible base dimensions.** Almost no C++ alternative has this.
2. **Its database**: 269 definitions with 426 names, 144 symbols and 42 prefixes. It holds a lot of knowledge, and users have files of their own.
3. **The model**: a unit is a transformation over a product of base units, made of scale, offset and logarithm.
4. **Its grammar** is the common language of CF and netCDF: `kg m-2 s-1`, `lg(re 1 mW)`, `days since 2000-01-01`.
5. **The converter as a separate object**, reusable for whole arrays.
6. **Names without case and symbols with case**, with automatic plurals.
7. **The command-line tool.**

All of this is kept.

## 2. What it does not do well

### Structure

| udunits2 | udu++ |
|---|---|
| Error state, scanner buffers and parser variables are global | Errors are values; everything hangs from a `System` |
| Reading a name may write to a cache, without locks | Everything is thread-safe |
| The text that was written is lost: only the product of base units is left | An expression layer next to the meaning |
| Units cannot be removed or listed, nor their origin known | All the definitions can be queried, with their origin |
| Deep copies of units | Immutable nodes: a copy is a pointer |

### Accuracy (checked)

- 1 ft to 0.3048 m gives 0.99999999999999989, because the factor is computed as a·(1/b).
- `mg/L` and `g/m3` are different units.
- Units are written with 15 digits, so some do not survive being written and read back.

### Silent misreadings (checked)

| Input | udunits2 |
|---|---|
| `m^0.5` | 5 |
| `1 234 m` | 234 m |
| `s @ 5` | a date in the year 5 |
| `W m²` in Latin-1, read as UTF-8 | W·m |

[Grammar](grammar.md) has the complete catalogue.

### Semantics (checked)

- **Offsets are dropped without notice**: `2 degC` and `degC/m` become kelvin. Nothing tells a temperature from a difference of temperatures.
- **Reciprocals are always convertible**: `s` to `Hz`, `m/s` to `s/m`.
- **Dimensionless units are all the same**: `rad`, `sr` and 1. This one remains in udu++; see [Kinds of dimensionless units](dimensionless.md).

## 3. What its users have to do instead

The R package `units` contained a second units library: another parser, another registry, another simplifier and another formatter. Each piece answered a gap:

| Piece in `units` | Gap in udunits2 | In udu++ |
|---|---|---|
| A tokenizer that keeps the symbols as written | The expression is lost | `Unit::terms()`, `Unit::str()` |
| 518 lines to install, remove, override and restore units | No removal, origin or atomic changes | `System::install()`, `System::remove()` |
| A search by brute force to simplify units | No factor of a simplification | `simplify()` |
| Looking for `(re` in the text of a unit | No query for the type of scale | `Unit::kind()` |
| Reading the XML again to list the units | No enumeration | `System::entries()` |
| Mixed units as a list of objects | No conversion of arrays with many units | `Mixed` |

Speed followed the same pattern. udunits2 took 11 to 18% of the time of an operation; the rest was logic that existed only because the library works with strings. `m / km` took 410 µs and read text 18 times, for one product and one factor.

## 4. Levels of compatibility

1. **Data**: the XML files of udunits2 are read, with the same values.
2. **Tool**: `udu` has the options of `udunits2` that make sense.
3. **C interface**: a layer over the library, [`libudunits2`](../udunits2.md), with the same symbols. It keeps the global state (the status and the handler of messages) to itself, and translates the old forms of dates, which are common in files. It does not reproduce the misreadings: those texts are an error.

## 5. Upstream

Three plain bugs of the scanner of udunits2 were found on the way: a hang with `nano` and `info` (only in the development branch), bytes from 0x80 taken as the end of the input, and line breaks copied to the standard output. They could be reported.
