# Database files

A file with units, for `System::load_file()`, as in the [guide](guide.md#new-units), or for the option `-x` of the [command line](command-line.md). The format is a subset of YAML; the [design document](design/database.md) explains why. The XML files of udunits2 are read too, in UTF-8 or in ISO-8859-1 if their first line says so.

```yaml
format: 1

prefixes:
  - names: kilo
    symbols: k
    value: 1e3

units:
  - names: [meter, metre]
    symbols: m
    base: length

  - names: kilogram
    symbols: kg
    base: mass

  - names: second
    symbols: s
    base: time

  - names: radian
    symbols: rad
    base: angle
    dimensionless: yes

  - names: newton
    symbols: N
    def: m.kg/s^2

  # Irregular plural after "|"; nothing after "|" means no plural
  - names: [international_foot|international_feet, foot|feet]
    symbols: ft
    def: 0.3048 m

  - names: percent|
    symbols: '%'
    def: 0.01
```

## Keys

| Record | Key | Meaning |
|---|---|---|
| both | `names` | Identifiers without case. In units, a regular plural is added |
| both | `symbols` | Identifiers with case, without plural |
| both | `comment` | Ignored |
| prefix | `value` | A positive number |
| unit | `def` | An expression, in the [grammar](grammar.md) of the library |
| unit | `base` | Name of its dimension, for a base unit |
| unit | `constant` | `pi`: the exact constant |
| unit | `dimensionless` | `yes` for base units such as the radian, which convert to 1 |
| unit | `override` | `yes` to change the meaning of identifiers that exist |
| unit | `description` | Free text |

In `def`, a number that divides takes the next factor with it, unlike in the XML of UDUNITS-2: write `(1/2) m` for half a metre.

A unit needs one of `def`, `base` or `constant`, and at least one name or symbol. The first ones are the preferred ones. An unknown key is an error.

The units can be grouped in categories, with a name of your own in lower case. Then, all of them must be in one:

```yaml
format: 1

units:
  metric:
  - names: meter
    symbols: m
    base: length

  imperial:
  - names: foot|feet
    symbols: ft
    def: 0.3048 m
```

The library does not use the category, but it is in the definition of each unit, for programs that list them.

## Syntax

- UTF-8, with spaces and not tabs. Two levels of indentation.
- Values are plain text, text with `'single'` or `"double"` quotes, or a list `[a, b]`. A list of one element needs no brackets.
- A value of a unit or of a prefix goes on in the following lines if they are indented more than the keys. Each line break is a space. A comment or a blank line ends the value.
- Comments start with `#`, at the beginning of a line or after a space.
- Quotes are needed where YAML needs them: values that start with `%`, `'`, `"`, `@`, `#`, `[`…, or that contain `: `.
- Anchors, tags, blocks of text (`|`, `>`), nested lists, several documents and repeated keys are errors.

## Loading

Units can be in any order, because definitions may refer to units defined later. Everything is loaded, or nothing is:

- An unknown unit or a circular definition is an error.
- What can be read already keeps its meaning. To define it again with the same meaning has no effect; with another one, it is an error, unless the record says `override: yes`. Then, the units defined in terms of it follow the change.
- Prefixes cannot be redefined.

## Built-in database

It is `data/units.yaml`, in this same format. The library contains it, so the file is not needed to run a program. It derives from the database of UDUNITS-2, with some [differences](../data/DIFFERENCES.md).

The category of its units is the file of UDUNITS-2 where they come from: `base` and `derived` for those of the SI, `accepted` for those accepted for use with the SI, and `common` for the rest.

<!--! <div style="display:none">@subpage md_data_2DIFFERENCES</div> -->
