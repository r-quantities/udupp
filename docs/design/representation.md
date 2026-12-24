# Design: representation

The figures come from evaluating the database of udunits2 with exact arithmetic, and from a prototype in C++ (i7-1260P, `-O2`). Logarithmic definitions (8 of 269) were left out of the scale statistics.

## 1. What the data says

| Question | Result |
|---|---|
| Can every scale be exact? | Yes: all 261 non-logarithmic definitions, 12 of them with a power of π |
| Is `double` enough? | Only 80 of 261 scales are exactly a `double` |
| Error of udunits2's `a·(1/b)` | Not the nearest `double` in 1221 of 3464 conversions between compatible units (35%) |
| Do 64-bit fractions suffice (×2ᵃ·5ᵇ·πᶜ)? | For definitions, yes (max. 45 bits). For their **cubes, no**: 64 of 261 exceed 63 bits |
| Size as a product of primes | At most 8 distinct primes; the largest is 86,030,597 |
| Base dimensions per unit | At most 4, exponents from −3 to 4 |

## 2. One structure for everything

A sorted list of `(base, rational exponent)`:

| Part | Bases | Example: `km^(1/2)/h` |
|---|---|---|
| Dimension | Base units | m^(1/2) · s⁻¹ |
| Magnitude | Primes and π | 2^(−5/2) · 3⁻² · 5^(−1/2) |
| Expression | Symbols as written | km^(1/2) · h⁻¹ |

The three parts share the same code to multiply, divide, raise, compare and hash.

An alternative, 64-bit fractions times powers of 2, 5 and π, was discarded for two reasons:

- **Powers do not overflow**: they only multiply exponents.
- **Roots are exact**: √1000 is 2^(3/2)·5^(3/2). As a fraction, only 62 of the 261 scales would have a rational square root.

There is no need for a fallback to `double`: every literal is a finite decimal, so it is exact. A literal with more than 19 significant digits, or an exponent out of range, is an error. A negative scale (`degree_west`) needs a separate sign, and has no fractional powers.

### Cost

| Operation | Time |
|---|---:|
| Multiply dimension and magnitude | 18 ns |
| Same, plus hash and lookup in a table of 4000 units | 31 ns |
| udunits2, multiply and free | 81 ns |
| Factorise a typical literal | 1–5 µs |
| Factorise an 18-digit product of two large primes (worst case tried) | 2.2 ms |

Factorisation only happens when a numeric literal is read, never in the algebra. The usual case is cheap; hostile input is a consideration for fuzzing.

## 3. Layers

```
Unit (handle)  ->  Expression node  ->  Canonical node
                   km^1 h^-1            dimension: m^1 s^-1
                                        magnitude: 2^-1 3^-2 5^1
                                        scale: linear | affine | logarithmic | time
```

- **Canonical node**: what the unit means. Unique per system, so two units are equivalent if they point to the same node.
- **Expression node**: how it was written, as an ordered list of symbols and numbers with exponents. `km/h` and `km h-1` share it; `km/h` and `1000 m/h` do not.
- **Handle**: a pointer. Copying costs nothing.

Nodes are immutable. Redefining a unit creates new nodes; existing units keep their old meaning.

### Two notions of equality

| Units | Same expression | Equivalent |
|---|---|---|
| `km/h`, `km h-1` | yes | yes |
| `N m`, `J` | no | yes |
| `Bq`, `Hz` | no | yes |
| `ft`, `0.3048 m` | no | yes, exactly |
| `km`, `m` | no | no (only convertible) |

Clients need both: the first to decide whether a result keeps its label, the second to skip a conversion. udunits2 only offers the second, with rounding errors.

## 4. Conversion

The factor between two units is the difference of their exponents, still exact. The converter then picks the operation:

| Factor | Operation | Example |
|---|---|---|
| 1 | copy | `N m` → `J` |
| integer | multiply | `km` → `m` |
| 1/integer | divide | `m` → `km` |
| other | multiply by the nearest `double` | `mile` → `km` |

The numeric value is computed once per converter, in extended precision.

## 5. Decisions

1. `==` on `Unit` means equivalence; `same_expression(a, b)` is separate.
2. Nodes are owned by the system until it is destroyed. Handles are plain pointers without reference counting; memory grows with the number of distinct units.
3. Everything is safe across threads. Creating units modifies the shared table and takes a lock; reading, comparing and converting do not.

## 6. Points and differences

The meaning of a unit (`Canon` in the code) has three forms. A value v stands for:

| Form | Quantity in base units | Examples |
|---|---|---|
| plain | magnitude · (v + offset) | `km`, `degC`, `dB/m` |
| level | reference · exp(magnitude · v) | `dBm`, `lg(re 1 mW)` |
| instant | magnitude · v + origin, in seconds since 1970-01-01 | `days since 2000-01-01` |

- **The logarithm of a ratio is a base unit**, `ln(re 1)`, present in every system. ln(10) and ln(2) are exact constants of a magnitude, like π. So `dB` is 0.1·ln(10) of that unit, and `dB/m` needs nothing special.
- **Equal meanings are equal**: a shift of a level becomes part of its reference, so `lg(re 1 mW) @ 3` equals `lg(re 1 W)`.
- **`dB` is to `dBm` what `K` is to `degC`**: always a difference in sums, and a level whose reference is 1 in conversions and comparisons (20 dB is a ratio of 100).

| Operation | Result |
|---|---|
| 30 dBm + 3 dB | 33 dBm |
| 30 dBm − (−3 dBW) | 3 dB |
| 30 dBm + 30 dBm | error |
| 3 days since 2000-01-01 − 12 h since 2000-01-02 | 1.5 days |
| 1 dB + 1 | error: a logarithm and a plain number |

Three consequences:

- **A number in front makes a product, and a prefix does not.** `1 degC` inside a unit is a difference, while `mdegC` keeps its zero: 25000 mdegC is 25 degC.
- **`dBm.difference()` is `dB`**: the first unit of the database with that meaning. If there is none, it is `delta_dBm`, which can always be read.
- **Dates are kept as instants.** The canonical text is in UTC and in the standard calendar: `days since 2000-01-01 06:00 +6` is written `days since 2000-01-01`. A second 60 is only valid at 23:59:60 UTC, and is the same instant as the next midnight.

**A unit without its own zero is always a difference in sums**, kelvin included. It could be read either way, and one uniform rule avoids exceptions:

| Operation | Result |
|---|---|
| 20 degC + 10 K | 30 degC |
| 20 degC − 10 K | 10 degC |
| 20 degC − 283.15 K | −263.15 degC; to subtract temperatures, convert one of them first |
| 20 degC < 300 K | compared as temperatures |
