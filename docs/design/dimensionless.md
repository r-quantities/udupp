# Design: kinds of dimensionless units

**Status: a possible future extension, not planned.** Today the radian is the only dimensionless base unit, and it converts freely to 1 and to any other number (decision 15). The proposal comes from three papers by David Flater (NIST):

| Paper | Main idea |
|---|---|
| Redressing grievances with the treatment of dimensionless quantities in SI. Measurement 109 (2017) 105–110 | The formal model: units such as `rad`, `atom` or `bit` are subtypes of the unit 1 |
| A system of quantities from software metrology. Measurement 168 (2021) 108435 | Application to software: nearly everything is counted, so a missing unit hides what was measured. Data is best treated as a dimension |
| Unit one is intrusive. Metrologia 61 (2024) 033002 | History and criticism of the unit 1 in the SI brochure; it proposes to allow dimensionless units that differ by kind |

## 1. The model of 2017

- **Subtypes.** A unit is a subtype of another if it can replace it in any sum: `neutron` of `nucleon`, `nucleon` of `entity`, everything of 1. A sum is expressed in the closest common supertype, so information is only lost when it must be.
- **Three families under 1**: counts of events, counts of entities, and ratios with a meaning (angles, mass fraction).
- **Scale factors are not units**: `%`, ppm or π are numbers, and say nothing about the kind.
- **Reduction to 1 uses the coherent unit first**: a byte is 8 bits, and then 8.
- **Limits**, as the author states: it does not track kinds of quantities. Rainfall and distance are both metres.

## 2. Where udu++ stands

What we already have: `rad` is a base unit marked as dimensionless, its presence is kept (`J/rad` differs from `J`), numbers are exact factors without a kind, and the coherent reduction is right.

What is missing: conversions and sums ignore the mark, so all dimensionless units are interchangeable. Results today:

| Operation | Result |
|---|---|
| 1 rad + 1 byte | 9 rad |
| 60 rpm to Hz | 6.28 Hz (one turn per second is 1 Hz) |
| 1 sr to rad | 1 rad |
| 1 bit/s to Bq | 1 Bq |

`bit`, `byte`, `count` and `Bq` are plain numbers in the database, so there is nothing to tell them apart.

The user can already create a strict dimension: `passenger` as a base unit never becomes 1, and 23 kg/passenger · 10 passenger = 230 kg. There is nothing between that and a plain number, except for the radian.

## 3. Possible extension

Generalise what the radian has: a **kind** is a base unit that can be dropped. Any unit may define one (`base: data`, `dimensionless: yes`). One rule replaces the present one:

> Two units are compatible if they are equal in the real dimensions, and one of them becomes the other by dropping whole kinds.

| Case | Conversion | Sum |
|---|---|---|
| `byte`, `bit` (same kind) | yes | in the unit of the left |
| `rad` to 1, `J/rad` to `J` | yes | in the general unit: rad + 1 gives 1, not rad |
| 1 to `rad`, `m/m` to `rad` | yes, because it is requested | as above |
| `rad` and `bit` | error | error |
| `rad^2` and `rad` | error | error |

Notes:

- **Difference with the paper**: there, `rad + bit` has 1 as a common supertype, so the sum is formally possible. We make it an error, as otherwise nothing is prevented.
- **Going from 1 to a kind** is not valid in the paper without saying so. In udu++ a conversion is always an explicit request, and arc/radius to `rad` is common, so it is accepted; a sum never does it.
- **Cost**: the check is only needed if the dimensions differ, so usual conversions do not get slower. The representation does not change.
- **Existing exceptions disappear**: the radian is one kind among others.

### What would change

The rule alone only affects angles, because `bit` and `byte` are plain numbers until the database gives them a kind.

| Operation | Today | With the rule | Needs the database too |
|---|---|---|---|
| 1 sr to rad | 1 rad | error | no |
| 1 rad + 1 | 2 rad | 2 | no |
| 1 degree + 1 | 58.3 degree | 1.017 | no |
| 1 J/rad + 1 N m | 2 J/rad | 2 N m | no |
| 1 rad + 1 byte | 9 rad | error | yes |
| 1 bit/s to Bq | 1 Bq | error | yes |
| 60 rpm to Hz | 6.28 Hz | error | yes, and `Hz` with a kind |

In the code: the compatibility check, and the unit of a sum. The public interface would not change.

### Drawbacks

- **Some correct sums with angles become errors.** Tangential acceleration `r α` is in m rad/s^2 and centripetal `r ω^2` in m rad^2/s^2; the same happens in `θ + θ^3/6`. They would need a conversion to m/s^2 or 1 first. Accepting different powers of the same kind avoids it, but then `sr` converts to `rad` again.
- **Two steps avoid the check**: `rad` to 1 and 1 to `bit` are both valid.
- **Existing code** that works with udunits2 would fail, above all if `Hz` has a kind.

### Hierarchies: not now

`neutron + proton = nucleon` needs parents. With products the result can be ambiguous: neutron·proton + proton² may be nucleon·proton or nucleon². A strict system needs an extra rule for that. A single level covers the errors seen above, and parents can be added later without changing the meaning of existing units.

### Contents of the database

To decide when reviewing it:

| Unit | Today | Proposal |
|---|---|---|
| `bit`, `byte` | 1, 8 | kind `data`, base `bit` |
| `Bq` | 1/s | `decay/s`, with a kind for decays |
| `Hz` | 1/s | a kind of its own for periods. Then rpm to Hz is an error instead of a wrong factor 2π, and Hz to 1/s is still 1 |
| `count` | 1 | a kind |
| `%`, `ppm`, `pi` | numbers | the same |
| `mol` | base unit | the same: the SI defines it so |

Giving `Hz` a kind has more consequences than the rest: 1/s + Hz gives 1/s, and `J/Hz` keeps the kind.

### Left out

- **Kinds of quantity** (torque and energy, rainfall and distance): the paper itself considers it over-ambitious.
- **Named ratios** (mass fraction): possible for the user as a kind, but `kg/kg` still cancels.
