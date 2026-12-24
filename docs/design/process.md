# Process

1. **Analysis.** The code of udunits2 and of the R package `units` was read and measured, other libraries were reviewed, and 441 difficult inputs were run through two versions of udunits2. They are now a test, `tests/unit/cases.tsv`.
2. **Decisions**, one round for each topic: grammar, representation, database, interface. Prototypes answered the open questions: whether every definition of udunits2 has an exact magnitude, whether a stricter grammar can read the whole database, and how an R object should refer to a unit. They were thrown away; the documents keep their results.
3. **First milestone**: representation, parser, database, conversion and the `udu` command.
4. **Second milestone**: logarithmic units, dates, sums and comparisons, and arrays with one unit per element.
5. **First client.** The R package `units` was moved from udunits2 to udu++. What its bindings had to do by themselves was moved to the library when other bindings would need it too.
6. **C interface of udunits2**, a separate library over udu++. It is checked with the tests of udunits2 itself.

One principle runs through all of it: **uniform rules without special cases**. When a rule gives an unexpected reading of some text, the text is changed, not the rule.

## Pending

Nothing for the first version. Two possible extensions of the database are in [Database](database.md#5-contents).
