# Changes

Versions have three numbers, as in [semantic versioning](https://semver.org). The first one changes when existing programs may need changes, the second one when something is added, and the third one for corrections. Before 1.0, the second one does the work of the first, and the third one that of the other two.

A program can also break without an error of the compiler. These changes count as incompatible too:

- a text that is read as another unit, or that is not read any more;
- another value for a unit of the built-in database, even to correct it;
- another canonical text for a unit, because programs store it.

To need a newer compiler counts as something added, never as a correction. The oldest ones are in the [README](README.md#building).

## 0.1.0 (in development)

First version.
