# Replacing udunits2

udu++ can take the place of the library of UDUNITS-2. With the option `UDUPP_UDUNITS2`, it is [built](../README.md#building) with a layer that has the same functions: a `libudunits2`, and its headers `udunits2.h` and `converter.h`.

```
cmake -S . -B build -DUDUPP_UDUNITS2=ON -DCMAKE_INSTALL_PREFIX=/opt/udupp
cmake --build build && ctest --test-dir build
cmake --install build
```

The prefix is given to the first command because the library remembers where its database is installed.

The name of the library and its binary interface are those of the original one, so existing programs do not need to be compiled again:

```
LD_LIBRARY_PATH=/opt/udupp/lib64 program    # or lib
```

The option is off by default, because an installation in the same prefix as UDUNITS-2 overwrites it. On Windows it needs MinGW-w64, because the headers of UDUNITS-2 redefine `snprintf` with Visual Studio. New programs should use the [C++ interface](guide.md).

It follows version 2.2.28, whose headers it uses without changes, and passes all the tests of that version (`testUnits.c`). They are run with `ctest` if [CUnit](https://cunit.sourceforge.net) is installed before the first command, except on Windows. The interface of version 1, `udunits.h`, is not available.

## Database

`ut_read_xml(NULL)` reads the file named by the environment variable `UDUNITS2_XML_PATH`, as always. Without it, it uses the database inside the library, which has some [differences](../data/DIFFERENCES.md) with the original one. Any other path can be an XML file of UDUNITS-2 or a file of udu++. Some files that the original refuses are read, such as those that define twice the same base unit.

Programs can also build a system, or change one, with `ut_new_base_unit`, `ut_map_name_to_unit`, `ut_add_name_prefix` and the like. As in the original, a unit that is given a name is not written with it until `ut_map_unit_to_name` says so. The second of `ut_set_second` must be a base unit.

## Differences

With the same database, units that both libraries accept have the same meaning, with one exception: years with five digits, such as `12345-01-01`, which the original reads as 1234. The database inside the library has other values for some units, such as `eV` and `gallon`, and reads `nmi` as a nautical mile: see its [differences](../data/DIFFERENCES.md). Otherwise, the layer follows the original: the format of the texts, the encodings, the reciprocal conversions and the status of the errors.

**Dates.** The library of udu++ is strict, but the layer also accepts the old forms, which are common in files: `days since 19700101T1200`, `days since 1970`, `days since 1-1-1 0`, `days since -4712-01-01`, year 0 as year 1, and `after`, `from`, `ref` and `@` instead of `since`.

**These texts are an error**, because the original reads something else than what they say:

| Text | UDUNITS-2 reads |
|---|---|
| `m2.5`, `m^2.5` | 0.5 m², 5 m² |
| `m -2`, `m+2` | -2 m, m² |
| `10-3 m`, `1 234 m` | 0.001 m, 234 m |
| `days since 1970-02-30` | 1970-03-02 |
| `days since 1582-10-10` | 1582-10-20 |
| `days since 1970-13-01` | 1970-01-01 04:00 |
| `days since 1970-01-01 12:00 +15` | There are no zones beyond 14 hours |

A few more are an error because they have no meaning for udu++: integers with more digits than an exact magnitude can hold, factors of units with an origin in a text (`2 (K @ 273.15)`, `(K @ 273.15) m`) and powers beyond 255. The [grammar](grammar.md) has all the rules.

**More is accepted**: spaces around operators, `m²s⁻¹`, parentheses in exponents, `dB`, and `s⁻¹`, which the original writes but does not read.

**Functions**:

- `ut_scale` and `ut_offset` fail for a unit of time with an origin, and `ut_log` for one or for a level. The original gives units that cannot be used. These functions and `ut_offset_by_time` also fail for infinite numbers and NaN.
- `ut_get_converter` between a time with an origin and one without it, such as `days since 2001-01-02` and `min`, counts from 2001-01-01, as `ut_encode_time`. The original only gives that result for `s`: for the rest it reads the scale of the unit as if it were an origin. For `ut_are_convertible` they are not convertible, in both.
- `ut_format` writes the logarithms with a base that is not 2, e or 10 so that they can be read back. The number of the original is the inverse.
- Units whose exponents are not integers, and products of `dB`, which udu++ has, are an error here, because the interface cannot describe them.
- `cv_get_expression` writes all the digits of the numbers of a conversion between units, and fewer parentheses.
- Visitors receive a base unit as a basic unit. The original sometimes gives a product of one unit.
- Conversions are rounded only once, so the last digits can be different.
- The texts of the messages are different.
