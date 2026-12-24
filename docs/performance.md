# Performance

How fast udu++ is, compared with udunits2. Each operation is repeated for at least 5 milliseconds, and the time is divided by the number of repetitions. That is one run. The runs of the two libraries alternate, so that changes in the speed of the computer affect them alike. Each cell has the mean of 21 runs and, in brackets, their standard deviation. A ratio above 1 means that udu++ is faster.

<!-- benchmark: begin -->

Measured on 2026-12-24 with udu++ 0.1.0-dev, udunits2 2.2.28, GCC 16.2.1 20261029 (Red Hat 16.2.1-3) and 12th Gen Intel(R) Core(TM) i7-1260P.

| Operation | udunits2 | udu++ | Ratio |
|---|---:|---:|---:|
| Load the database | 3.23 (0.11) ms | 1.28 (0.03) ms | 2.53 |
| Read `km/h`, seen before | 1.23 (0.01) µs | 19.5 (0.1) ns | 63.2 |
| Read `W/(m2 K)`, seen before | 1.48 (0.04) µs | 19.9 (0.3) ns | 74.3 |
| Read `kg m2/s3`, new | 1.51 (0.03) µs | 1.43 (0.11) µs | 1.05 |
| Read `days since 1970-01-01 12:00`, new | 761 (16) ns | 1.22 (0.02) µs | 0.62 |
| Read `lg(re 1 mW)`, new | 1.13 (0.19) µs | 3.06 (0.18) µs | 0.37 |
| Write `km/h` | 601 (7) ns | 2.58 (0.02) ns | 232 |
| Write `km/h` with a format | 766 (9) ns | 60.2 (3.0) ns | 12.7 |
| Divide `km` by `h`, repeated | 161 (21) ns | 5.05 (0.29) ns | 31.8 |
| Multiply, 600 different pairs | 74.9 (0.9) ns | 102 (2) ns | 0.74 |
| Compare `degF` with `degC` | 2.53 (0.02) ns | 0.941 (0.021) ns | 2.69 |
| Create the converter of `degF` to `degC`, repeated | 19.2 (0.6) ns | 4.05 (0.09) ns | 4.75 |

| Time per element | udunits2 | udu++ | Ratio |
|---|---:|---:|---:|
| Convert `km` to `m` | 0.331 (0.054) ns | 0.150 (0.002) ns | 2.21 |
| Convert `m` to `km` | 0.303 (0.005) ns | 0.512 (0.007) ns | 0.59 |
| Convert `mile` to `km` | 0.321 (0.003) ns | 0.151 (0.001) ns | 2.13 |
| Convert `degC` to `K` | 0.278 (0.003) ns | 0.164 (0.004) ns | 1.70 |
| Convert `degF` to `degC` | 0.304 (0.003) ns | 0.498 (0.004) ns | 0.61 |
| Convert `dBm` to `W` | 9.63 (0.12) ns | 9.67 (0.11) ns | 1.00 |
| Convert `W` to `dBm` | 3.46 (0.02) ns | 7.42 (0.04) ns | 0.47 |
| Convert four mixed units to `m` | – | 2.28 (0.06) ns | – |
| Multiply mixed units | – | 2.50 (0.42) ns | – |
| Prepare a sum of mixed units | – | 4.32 (0.04) ns | – |

<!-- benchmark: end -->

## What is behind the figures

- **Texts and operations are remembered.** A `System` keeps every unit that it has read, and each thread its latest operations. In a program that uses the same units again and again, which is the usual case, reading them is a lookup.
- **New texts take about the same as in udunits2, or longer.** Magnitudes are factorised to keep them exact, and the unit is stored to be found the next time. "New" means a unit that did not exist, with a different text in each call; the name of the row is only an example of them.
- **Many different products** do not fit in what a thread remembers, and each one is computed exactly and looked up. That costs about the same as in udunits2, or a bit more.
- **Writing a unit without a format** only copies the text that it already has. udunits2 does not keep how a unit was written, and builds the text from its base units, so both do not write the same: `km/h` is `0.277777777777778 m.s-1` there.
- **Some conversions divide.** From `m` to `km`, the value is divided by 1000 instead of multiplied by 0.001, which cannot be represented. It takes longer, and the result is the closest `double`. For the same reason, the conversion to `dBm` uses `log10`, which gives exactly 30 for 1 W.
- **Mixed units** are arrays with one unit per element, which udunits2 does not have. A sum is prepared by converting both operands, so that adding them is then plain arithmetic.

The deviation is that of the runs of one execution of the benchmark. From one execution to another, some rows change by more than that: differences of 10 or 20% between the libraries do not mean much.

In the first table, times of a few nanoseconds include the loop that repeats the operation, which is of the same order. Their ratios are only a guide.

The arrays have 10,000 elements and fit in the cache of a core. With larger ones, memory limits both libraries. udunits2 is the one installed in the system, with the compiler options of its distributor.

## Measuring again

The tables are in the repository, in `docs/performance.md`, and generating the documentation does not measure anything. These commands do it, and write the new tables in that file. They need udunits2 and its headers.

```
cmake -S . -B build -DUDUPP_BENCH=ON -DUDUNITS2_VERSION=2.2.28
cmake --build build --target benchmark
```

`UDUNITS2_VERSION` is only for the text above the tables, because udunits2 does not tell its version. The computer should be idle. If its cores are not all alike, choose one: `taskset -c 0 cmake --build build --target benchmark`.
