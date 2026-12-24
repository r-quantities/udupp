# Differences with the UDUNITS-2 database

The values are still those of UDUNITS-2. Reviewing them (2022 prefixes, constants of the 2019 SI, missing units) is pending.

| Change | Reason |
|---|---|
| `pi` is the exact constant | A decimal approximation is not exact |
| `pi`, `amu`, `avogadro_constant`, `percent` and `TNT` have no plural | `<noplural/>` has no effect in UDUNITS-2 because of a bug |

Loading the XML of UDUNITS-2 gives the same result: these two changes are applied when reading it.
