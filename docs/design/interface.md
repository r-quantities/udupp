# Design: interface

The interface is documented in `include/udu/udu.hpp` and, by example, in the [guide](../guide.md). This document gives the reasons.

## 1. Principles

- **One core without exceptions.** Every operation that may fail has a `try_` version that returns `Result<T>`. The short version throws `udu::Exception`, with the same `Error`. A program chooses in each call.
- **No global state.** Everything hangs from a `System`, whose `const` functions can be called from several threads.
- **`Unit` is a handle of the size of a pointer**, valid as long as its `System`. Combining units of two systems is an error.
- **A conversion is a value.** `Converter` can be stored, queried and applied to arrays.
- **A compiled library with one public header.**
- **What other clients would need too belongs in the library.** What only concerns one of them does not.

## 2. Text

`Unit::str()` is the canonical text: reading it gives the same expression, in both reading modes. That makes it a safe way to store units. `Unit::str(Format)` is for people, and has no such promise.

Factors are in alphabetical order in the text, so `kW h` is written `h kW`. Units written alike are the same node, whatever the order.

## 3. Sums

The rules for points and differences live in one function, `try_combine()`, for temperatures, levels and dates alike. It does not touch the data: it returns the unit of the result and one converter for each operand, so the arithmetic is plain afterwards, in whatever language or library the data is.

## 4. Exponents

Exponents are exact fractions. `pow()` accepts a `double`, and finds the simplest fraction that equals a `double` up to rounding error, with a denominator of at most 10000: `1.0/3` and `2.53` work. A raw result of a fit, such as `0.7512345`, is an error, because its last digits mean nothing.

## 5. Arrays with one unit per element

`Mixed` has no storage of its own: it is a view of the values, an integer for each element, and the list of distinct units. The first integer can be 0 or 1, so clients in both kinds of languages pass their arrays without copying.

The functions for `Mixed` do not have rules of their own either. They call the ones for `Unit` once for each distinct pair of units, and apply the result to the elements. Treating an ordinary array as one of these was measured and discarded: with a million values, operations of the R package took from 4 to 7 times longer, because of the integers.

## 6. One way to do each thing

Before publishing the interface, what no client used or could be done in another way was removed:

- **The factor of a simplification.** `converter(u, simplify(u))` gives the same, and is exact when the factor is the inverse of an integer. The quantity of a level works in the same way: `converter(u, exp(u, base))`.
- **The dimension of a unit**, which is `base().terms()`.
- **The conversion of a `double` to a fraction**, which only `pow()` needs.
- **What a level refers to**, which only `exp()` needs.
- **A separator for the number of a unit** other than that of its factors.

## 7. Changes to the definitions

`try_load()`, `install()` and `remove()` are all or nothing. A class `Transaction`, with methods to define and to remove, was tried and dropped:

- nothing needed to mix definitions and removals in one step;
- forgetting to commit it compiled, and did nothing;
- mixing raised questions of order, and one of them was a real bug.

It can be added later on top of what exists. The price is that prefixes are only defined through a file or its text.

`install()` returns the identifiers that changed their meaning, with the unit that they were, because every client wants to tell its user.

Units that exist keep their meaning when a definition changes; only what is read afterwards sees the change.
