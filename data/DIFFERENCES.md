# Differences with the UDUNITS-2 database

All the values were reviewed against their sources before the first version. Loading the XML of UDUNITS-2 still gives its values; only the plurals of the last section are also corrected there.

## Constants of the current SI

Those of UDUNITS-2 are from CODATA 1986 (`eV`, `u`) and 2006 (`e`, `avogadro_constant`).

| Unit | UDUNITS-2 | Here | Source |
|---|---|---|---|
| `eV` | 1.60217733e-19 J | 1.602176634e-19 J, exact | [1] |
| `e` | 1.602176487e-19 C | 1.602176634e-19 C, exact | [1] |
| `avogadro_constant` | 6.02214179e23/mol | 6.02214076e23/mol, exact | [1] |
| `u` | 1.6605402e-27 kg | 1.66053906892e-27 kg | [1] |
| `faraday` | 9.648531e4 C | `avogadro_constant mole e` | [1] |
| `dobson` | 446.2 µmol/m² | 10 µm of ideal gas at 0 °C and 1 atm, 446.15 µmol/m² | [2] |

Only `u` has an uncertainty, so it is the only one that a new CODATA can change. The descriptions of the base units are those of 2019 [3].

## Definitions instead of rounded values

UDUNITS-2 rounds these units to about seven digits, so 16 `avoirdupois_ounce` are not one `pound`. The relative changes are below 4e-7, and the results agree with the rounded values of [4].

| Units | Here |
|---|---|
| `avoirdupois_ounce`, `short_hundredweight`, `long_hundredweight` | `pound/16`, `100 pound`, `112 pound` |
| `grain`, `pennyweight`, `troy_ounce`, `troy_pound` | `pound/7000`, `24 grain`, `480 grain`, `5760 grain` |
| `assay_ton` | `(short_ton/troy_ounce) mg` |
| `slug`, `poundal` | `lbf s^2/ft`, `pound feet/s^2` |
| `force_ounce`, `force_pound` | The mass by `standard_free_fall` |
| `US_liquid_gallon`, `bushel`, `US_dry_gallon` | `231 inch^3`, `2150.42 inch^3`, `bushel/8` |
| `board_foot`, `register_ton` | `144 inch^3`, `100 feet^3` |
| `printers_point`, `circular_mil` | `0.013837 inch`, `(pi/4) mil^2` |
| `denier`, `darcy` | `g/(9000 m)`, `1e-7 Pa.s m^2/(s atm)` |
| `light_year`, `parsec` [5] | `299792458 (m/s) Julian_year`, `(648000/pi) au` |
| `sidereal_hour`, `sidereal_minute`, `sidereal_second` | Fractions of `sidereal_day` |
| `horsepower`, `UK_horsepower`, `metric_horsepower` | `550 feet lbf/s` (the first two), `75 m kgf/s` |
| `gilbert`, `oersted`, `unit_pole` | `(10/(4 pi)) A`, `(1000/(4 pi)) A/m`, `4e-8 pi Wb` |
| `statampere`, `statvolt` and the others of that system | `(1/2997924580) A`, `299.792458 V`, and products of both |
| `footcandle`, `footlambert` | `lumen/foot^2`, `(1/pi) cd/foot^2` |

The legal texts of these definitions were not read, except where there is a source.

## The survey foot

NIST does not recommend the US survey foot since 2023, and defines these units with the international foot [6].

| Unit | UDUNITS-2 | Here |
|---|---|---|
| `chain`, `rod`, `furlong`, `fathom` | With the survey foot | 66, 16.5, 660 and 6 `feet`, 2e-6 less |
| `acre` | 4046.87261 m² | 4046.8564224 m² |
| `acre_foot` | 1233.489 m³ | `acre foot`, 1233.48184 m³ |

`US_survey_foot`, `US_survey_yard` and `US_survey_mile` stay for old data, where an acre is `43560 US_survey_foot^2`.

## Levels of voltage and pressure

`BV`, `Bv`, `BµV` and `B_SPL` are levels of the square of the quantity, such as `lg(re (1 V)^2)`. In UDUNITS-2 they are `lg(re 1 V)`, so 10 V are converted to 10 dBV, when the convention is 20 log [7].

Here 100 V² are 20 dBV, and 20 dBV plus 6 dB are 26 dBV. The conversion between V and dBV is an error.

## New prefixes, symbols and units

| New | Notes |
|---|---|
| `quetta`, `ronna`, `ronto`, `quecto` | The prefixes of 2022 [8] |
| `nmi` for `nautical_mile` | In UDUNITS-2, `nmi` is read as a nano-mile |
| `pc`, `ly`, `P`, `dyn`, `G`, `Mx` | For `parsec`, `light_year`, `poise`, `dyne`, `gauss` and `maxwell` |
| `Da`, `dalton` | The same as `u` |
| `Np`, `neper` | `2 ln(re 1)`, about 8.686 dB |
| `M`, `molar` | `mol/L` |
| `hr` as a name of `hour` | In UDUNITS-2 it is another symbol. As a name, like `sec`, it is replaced by `h` |
| `Wh`, `watt_hour`, `Ah`, `ampere_hour` | With their prefixes: `kWh`, `mAh` |

These are missing on purpose:

- **Binary prefixes** (`Ki`, `Mi`...). `Kibit` would be read as `kibi` and `t`, a tonne, and `KiB` as a `kibibel`, because `B` is the bel.
- **`psu`**. Practical salinity is a number without a unit [9].

## Values that stay

- `year` is 365.242198781 days, because the CF conventions document that value [10].
- `oz` is a fluid ounce, not one of mass. Another meaning would change results without an error.

## Plurals

| Unit | Reason |
|---|---|
| `pi`, `amu`, `avogadro_constant`, `percent` and `TNT` have no plural | `<noplural/>` has no effect in UDUNITS-2 because of a bug |
| `pi` is the exact constant | A decimal approximation is not exact |

Both are also applied when the XML of UDUNITS-2 is read.

## Sources

1. [CODATA 2022](https://physics.nist.gov/cuu/Constants/Table/allascii.txt), NIST.
2. [Dobson unit](https://en.wikipedia.org/wiki/Dobson_unit), which gives 0.44615 mmol/m². Computed with the constants of [1].
3. [Defining constants of the SI](https://www.bipm.org/en/measurement-units/si-defining-constants), BIPM.
4. [Special Publication 811, appendix B.8](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b8), NIST.
5. [Resolution B2 of 2015](https://arxiv.org/abs/1510.06262), IAU, for the parsec.
6. [US survey foot](https://www.nist.gov/pml/us-surveyfoot/revised-unit-conversion-factors), NIST.
7. [Level of a quantity](https://en.wikipedia.org/wiki/Level_(logarithmic_quantity)). ISO 80000-3 was not available.
8. [SI prefixes](https://www.nist.gov/pml/owm/metric-si-prefixes), NIST.
9. [Discussion in the list of CF](https://cfconventions.org/mailing-list-archive/Data/9225.html).
10. [CF conventions, 4.4](https://cfconventions.org/Data/cf-conventions/cf-conventions-1.7/build/ch04s04.html).
