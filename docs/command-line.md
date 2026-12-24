# Command line

`udu` converts between units, in the manner of `udunits2`. It is [built and installed](../README.md#building) with the library.

```
$ udu -H "20 degC" -W degF
    20 degC = 68 degF
    x/degF = 1.8*(x/degC) + 32
```

With an empty `-W`, it gives the definition:

```
$ udu -H mile -W ""
    1609.344 m
```

Without `-H` or `-W`, it asks for them, or reads them from the standard input.

| Option | Meaning |
|---|---|
| `-H <have>` | Unit to convert from, with an optional amount: `"20 degC"` |
| `-W <want>` | Unit to convert to |
| `-R` | Allow reciprocal conversions, such as `s` to `Hz` |
| `-S` | Read strictly from left to right: `m/2 s` is (m/2)·s |
| `-U`, `-A` | Output in Unicode (`m²`) or in ASCII (`m^2`, the default) |
| `-r` | Report the identifiers of the database with two readings |
| `-x <file>` | Load more units on top of the database, from a [file](database.md). Can be repeated |
| `<database>` | File used instead of the built-in database |
| `-h` | Show the usage |
| `--version` | Show the version |

The exit status is 0 if everything was converted, 1 otherwise, and 2 for a wrong usage.
