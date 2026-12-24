# Grammar

How the text of a unit is read. The [design document](design/grammar.md) compares it with udunits2, and explains the reasons.

```
unit      = [ws] [ ["-"] quotient [shift] ] [ws]
quotient  = factor { (mul | div) factor }
factor    = primary [exponent]
primary   = number | identifier | "(" quotient ")" | log
log       = ("lg"|"log"|"ln"|"lb") "(" "re" (":"|ws) quotient ")"
exponent  = ("^"|"**") ( decimal | "(" rational ")" ) | superscript | ["-"] digits
shift     = "@" number | "since" date
mul       = [ws] ("*"|"·"|"⋅"|"×"|"∙"|"•"|".") [ws] | ws | "-" between identifiers
div       = [ws] ("/"|"÷"|"∕") [ws] | "per"
```

An empty text is the unit 1. The text must be UTF-8.

## Products and divisions

They have the same precedence, and are read from left to right: `J/kg K` is (J/kg)·K. There is one rule for numbers: **a number that divides takes the next factor with it**.

| Text | Meaning |
|---|---|
| `W/m^2/K` | W/(m²·K) |
| `J/kg K` | J·K/kg |
| `ml/min/1.73 m^2` | ml/min/(1.73 m²) |
| `1/2 m` | 1/(2 m) |
| `(1/2) m`, `0.5 m` | half a metre |

With `udu::ParseOptions::strict`, or `-S` in the [command line](command-line.md), numbers are like any other factor, and `1/2 m` is half a metre.

## Exponents

| Text | Meaning |
|---|---|
| `m2`, `m^2`, `m**2`, `m²` | m² |
| `s-1`, `s^-1`, `s⁻¹` | 1/s |
| `m^(1/2)`, `m^0.5` | square root of metre |
| `m^1/2` | m/2: `^` goes before `/` |

Without `^`, exponents are integers. They are exact fractions, never rounded.

## Identifiers

- **Names** (`metre`) have no case and have a plural. **Symbols** (`m`) have case and no plural.
- **Any unit takes one prefix**, whether they are names or symbols: `kilometre`, `km`, `mbar`.
- An exact match goes before a prefix: `min` is a minute, not a milli-inch.
- An identifier has no spaces.
- Digits at the end are an exponent, unless the whole word is a unit (`CO2`, if it is defined).

There are no exceptions for common abbreviations: `kph` is a kilophot, and `mph` a milliphot. Write `km/h` and `mi/h`.

## Offsets, dates and logarithms

| Text | Meaning |
|---|---|
| `K @ 273.15` | Kelvin with its zero at 273.15 K: degrees Celsius |
| `days since 2000-01-01` | Time since a date |
| `h since 2000-01-01 12:30 +2` | With a time and a zone |
| `lg(re 1 mW)` | Decimal logarithm of the ratio to 1 mW: a bel above it |
| `0.1 lg(re 1 mW)` | dBm |

- `lg` and `log` have base 10, `ln` base e, and `lb` base 2.
- A date is a complete `YYYY-MM-DD`, with an optional time (`HH:MM`, `HH:MM:SS`) and an optional zone (`Z`, `UTC`, `GMT` or a signed offset). It must exist in the calendar.
- An offset or a date can only be at the end of the unit, and not inside parentheses.
- Inside a product, a unit with an offset is a difference: `W/degC` is W/K. A level (`dBm`) can only be multiplied by a number; use its difference, `dB`.

## Rules

The code refers to these rules by their number.

| Rule | Text |
|---|---|
| G1 | The whole input must be consumed; any leftover is an error with its position |
| G2 | A sign may follow a separator only inside `^` or after `@`. The one exception is a leading minus, needed because `degree_west` is defined as `-1 degree_east`. It goes before a number or a parenthesis |
| G3 | Products and divisions have the same precedence, left to right. A number that divides takes the next factor with it, unless strict |
| G4 | An exponent is a rational number. Decimals need `^`; fractions need `^` and parentheses. `^` binds tighter than products and divisions |
| G5 | Two numbers cannot be adjacent; powers of numbers need `^`; `.` before a digit belongs to a number |
| I1 | At most one prefix |
| I2 | Every prefix applies to every unit, to names and symbols alike |
| I3 | An identifier is one token without spaces |
| I4 | Digits at the end of a word are an exponent, unless the whole word is a unit. A unit can only have such a name if the text before the digits is not a unit |
| T1 | `@` takes an offset, `since` takes a date |
| T2 | A full, existing date `YYYY-MM-DD`, with optional time and zone |
| T3 | `since` requires a time unit, not merely something convertible to one |
| L1 | Logarithmic units are levels: no nesting, and products only with their difference |
| U1 | Input is UTF-8; invalid bytes are an error |
