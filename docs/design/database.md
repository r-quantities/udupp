# Database

The format is described in its [reference](../database.md). This document explains why it is so.

## 1. A subset of YAML

The database of udunits2 is XML: 112 KB, hard to read and to edit. The same content takes 55 KB here, with one line for each fact.

- **A subset, with its own reader.** All the YAML that a table of units needs is lists, keys and text. A small reader has no dependencies, and an error gives the line and the reason.
- **Every scalar is text.** A YAML 1.1 reader turns `1e3`, `yes` or `NO` into numbers and booleans. Here numbers must stay as written, to be exact. Every valid file is still valid YAML with the same structure; a standard reader only has to be told to read everything as text.
- **An unknown key is an error**, so that typing mistakes are not ignored.
- **`names` and `symbols` are apart**, because they follow different rules: names have no case and have plurals.

The XML of udunits2 is read too, with the same meaning. It is always read strictly from left to right, as udunits2 does.

## 2. Embedded in the library

The built-in database is part of the binary, so there is nothing to find or to read when a program starts, and no error to handle. Files can be loaded instead of it, or on top of it.

## 3. Redefining units

- **What can be read already keeps its meaning**, prefixed units such as `km` included. A new definition cannot change the reading of an existing text by accident.
- **The same meaning again has no effect.** A file with extra units still loads if the built-in database adds one of them later.
- **Another meaning is an error, unless the record says `override: yes`.** The units defined in terms of the changed one follow it.
- **The rules are the same** for files and for units installed by a program.

All the definitions are kept, at most one for each identifier and origin (built-in, each file, user). Removing one uncovers the one that it hid, without reading any file again.

Only what a program installs can be removed. If it could remove a unit of the database, every definition that depends on it would be in question; `override` covers the real cases.

Every change resolves the whole database again, about 1 ms. It is simple and cannot leave anything half done. If many units have to be defined, one call with all of them is much faster than one call for each.

## 4. Names with final digits

`m2` is m², but `CO2` and `PM10` are names in use. An identifier may end in digits if the text before them is not a unit: `CO2` can be defined and `N2` cannot, as it is N². So a new definition never changes how an old text is read. The powers of such units need `^` or a sign: `CO2^2`, `CO2-1`.

## 5. Contents

The values come from udunits2, and all of them were reviewed before the first version, because changing one later is incompatible. The [differences](../../data/DIFFERENCES.md), next to the data, have the sources. The criteria were:

- **An exact definition, if there is one**, instead of a rounded value: 16 `avoirdupois_ounce` are one `pound`.
- **The current SI**, and the current recommendations about old units, such as `acre` with the international foot.
- **No wrong results in silence.** `dBV` is a level of V², so that V cannot be converted to it, instead of giving 10 log.
- **No unit changes its meaning** because of a more usual one: `oz` is still a fluid ounce. Only `nmi`, which was a nano-mile, does.

`mph` and `kph` are still a milliphot and a kilophot, as in udunits2. As units, they would need `kmph` too, which would be a thousand miles per hour, and so on. Converting them to m/s is an error, and `mi/h` and `km/h` have a single reading.

Two things were left out.

**Levels of voltage and pressure.** The convention is 20 log, and gains are in dB, which is 10 log of a power. A definition in the file cannot give both:

| Definition of `BV` | 10 V to dBV | 20 dBV + 6 dB |
|---|---|---|
| `lg(re 1 V)`, as in udunits2 | 10, wrong | 26, but the voltage is multiplied by 4 instead of 2 |
| `0.5 lg(re 1 V)` | 20 | 32, wrong: each dB counts double |
| `lg(re (1 V)^2)`, **chosen** | An error; 100 V² are 20 dBV | 26 |
| A new kind of level in the library | 20 | 26 |

The chosen one is never wrong in silence. The last one is the complete solution: a level that knows that its quantity is squared. It would change the meaning of `dBV`, which is incompatible, so it has to be decided before 1.0.

**Binary prefixes.** Every prefix applies to every unit, so `Kibit` would be read as `kibi` and `t`, a tonne, and `KiB` as a `kibibel`. They need a decision about the symbols of `bit` and `byte`. Adding them later is compatible, unless `B` stops being the bel.
