# Design of udu++

How udu++ came to be what it is: what was studied, what was decided and why, and how it was checked. To use the library, see the [guide](../guide.md) instead.

## Documents

| Document | Contents |
|---|---|
| [Decisions](decisions.md) | The numbered log of decisions. The other documents give the reasons |
| [Why a new library](motivation.md) | What udunits2 does well, what it does not, and what its users have to work around |
| [Other libraries](other-libraries.md) | What was taken from LLNL/units, Au, mp-units and pint, and what was avoided |
| [Grammar](grammar.md) | How udunits2 reads units, input by input, and where udu++ differs |
| [Representation](representation.md) | Exact magnitudes, interned nodes, points and differences |
| [Database](database.md) | Why a subset of YAML, and the rules to redefine units |
| [Interface](interface.md) | Principles of the C++ API, and alternatives that were discarded |
| [Validation](validation.md) | Checks against udunits2 and exact arithmetic, and speed |
| [Bindings](bindings.md) | What was learnt from the first client, the R package `units` |
| [Kinds of dimensionless units](dimensionless.md) | A possible extension, not planned |

## Process

1. **Analysis.** The code of udunits2 and of the R package `units` was read and measured, other libraries were reviewed, and 441 difficult inputs were run through two versions of udunits2. They are now a test, `tests/unit/cases.tsv`.
2. **Decisions**, one round for each topic: grammar, representation, database, interface. Prototypes answered the open questions: whether every definition of udunits2 has an exact magnitude, whether a stricter grammar can read the whole database, and how an R object should refer to a unit. They were thrown away; the documents keep their results.
3. **First milestone**: representation, parser, database, conversion and the `udu` command.
4. **Second milestone**: logarithmic units, dates, sums and comparisons, and arrays with one unit per element.
5. **First client.** The R package `units` was moved from udunits2 to udu++. What its bindings had to do by themselves was moved to the library when other bindings would need it too.
6. **C interface of udunits2**, a separate library over udu++. It is checked with the tests of udunits2 itself.

One principle runs through all of it: **uniform rules without special cases**. When a rule gives an unexpected reading of some text, the text is changed, not the rule.

## Pending

- **Contents of the database.** The values are still those of udunits2; see [Database](database.md#5-contents).
- **Windows and macOS** have not been tried.
