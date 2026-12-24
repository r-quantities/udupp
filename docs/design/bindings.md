# Bindings

The first client of udu++ is the R package `units`, which replaced udunits2 with it. This is what may be useful for other bindings; the changes for users of the package are in its own documentation.

## 1. How an object refers to its unit

Three ways were compared in prototypes:

| | Pointer to the unit | Object rebuilt from text (ALTREP) | Text |
|---|---|---|---|
| After saving and loading | null | rebuilt | works |
| Two copies are identical | **no** | yes | yes |
| Read without the package installed | – | the unit is **lost** | kept |
| A unit is redefined later | keeps its meaning | keeps its meaning | takes the new meaning |

**Text was chosen**: the canonical one, `Unit::str()`. The cost of reading it again is small, because a `System` remembers the texts that it has read (26 ns). A table in the package from strings to units saved less than 10% of the time of an operation, and was removed.

As objects hold no handles, the `System` can be replaced at any time, for instance to load another database.

How a unit is displayed is a separate matter: `Unit::str(Format)`, only when printing.

## 2. Arrays with one unit per element

The values, an integer for each one, and the distinct units as text, like a factor. Compared with a list of objects, 10⁵ values take 1.2 MB instead of 116 MB. `normalize()` gives the result a single form, so that equal objects are identical.

## 3. What the bindings do

Almost everything is a call to the library and a change of types. What is left is about R: missing values, attributes, recycling and encodings. **Text must be converted to UTF-8 on the way in, and marked as such on the way out**; the usual converters of Rcpp do neither.

Bindings that found themselves doing more than that led to new functions here: `simplify()`, `named()`, `with_symbols()`, `with_names()`, `try_log()`, `try_exp()`, `normalize()`, `numerator()` and `denominator()`, powers with a `double`, and `install()` and `remove()`.

To simplify a result and scale its values, use a converter from the full unit to the simplified one: it divides when that is exact.

## 4. Results

Microseconds, 10 values unless stated:

| Operation | With udunits2 | With udu++ |
|---|---:|---:|
| `m + km` | 68 | 8.5 |
| `m / km` | 416 | 7.6 |
| `log(m)` | 290 | 7.3 |
| `m + km`, 10⁶ values | 6230 | 7650 |
| Mixed units: sum, 100 values | 481 | 15 |
| Mixed units: product by 2, 10⁵ values | 56100 | 1320 |

Most of what is left is the dispatch of R.

## 5. What surprises users

These follow from the rules, and are the ones most likely to break existing code:

- `20 * degC` is a difference of temperatures. The package gives a warning.
- The subtraction of two temperatures in degC is in `delta_degC`.
- Twice a level (`2 * x` in dBm) and the ratio of two levels are errors.
- Factors are written in alphabetical order.

## 6. Open points in the R package

- `quantities` passes 690 of 694 checks. The other four need changes there: uncertainties of temperatures should be differences, two methods assume that mixed units are a list, and one test expects an error from the square root of a metre. Other packages that depend on `units` have not been checked.
- `install_unit("m", "1 mile", override = TRUE)` is an error, because a mile is defined from the metre. It was accepted with udunits2.
