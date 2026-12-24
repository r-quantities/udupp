# Design: database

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

The values are those of udunits2, with the [differences](../../data/DIFFERENCES.md) listed next to the data. A review is pending, checking each constant against its source:

- The prefixes of 2022 (ronna, quetta, ronto, quecto) and the binary ones are missing.
- The constants are older than the SI of 2019.
- Units in real use are missing, such as `M` (molar) or `psu`.
- `acre` uses the US survey foot.
- `BV`, `Bv`, `BµV` and `B_SPL` are defined as levels of power (10 log), but levels of voltage and pressure are 20 log by convention.
