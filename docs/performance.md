# Performance

How fast udu++ is, compared with udunits2. Each operation is repeated for at least 5 milliseconds, and the time is divided by the number of repetitions. That is one run. The runs of the two libraries alternate, so that changes in the speed of the computer affect them alike. Each cell has the mean of 21 runs and, in brackets, their standard deviation. A ratio above 1 means that udu++ is faster.

<!-- benchmark: begin -->

Measured on 2026-12-24 with udu++ 0.1.0, udunits2 2.2.28, GCC 16.2.1 20261029 (Red Hat 16.2.1-3) and 12th Gen Intel(R) Core(TM) i7-1260P.

| Operation | udunits2 | udu++ | Ratio |
|---|---:|---:|---:|
| Load the database | 3.42 (0.07) ms | 1.37 (0.03) ms | 2.50 |
| Read `km/h`, seen before | 1.27 (0.04) µs | 20.1 (3.3) ns | 63.1 |
| Read `W/(m2 K)`, seen before | 1.55 (0.03) µs | 19.5 (0.2) ns | 79.6 |
| Read `kg m2/s3`, new | 1.79 (0.49) µs | 1.84 (0.62) µs | 0.97 |
| Read `days since 1970-01-01 12:00`, new | 809 (27) ns | 1.36 (0.10) µs | 0.59 |
| Read `lg(re 1 mW)`, new | 1.13 (0.03) µs | 3.34 (0.23) µs | 0.34 |
| Write `km/h` | 633 (10) ns | 2.66 (0.04) ns | 238 |
| Write `km/h` with a format | 815 (12) ns | 57.3 (2.0) ns | 14.2 |
| Divide `km` by `h`, repeated | 158 (10) ns | 5.06 (0.09) ns | 31.1 |
| Multiply, 600 different pairs | 77.6 (0.8) ns | 90.4 (1.7) ns | 0.86 |
| Compare `degF` with `degC` | 2.60 (0.02) ns | 0.969 (0.021) ns | 2.68 |
| Create the converter of `degF` to `degC`, repeated | 19.1 (0.4) ns | 4.05 (0.07) ns | 4.72 |

| Time per element | udunits2 | udu++ | Ratio |
|---|---:|---:|---:|
| Convert `km` to `m` | 0.310 (0.003) ns | 0.158 (0.002) ns | 1.96 |
| Convert `m` to `km` | 0.304 (0.047) ns | 0.520 (0.011) ns | 0.58 |
| Convert `mile` to `km` | 0.312 (0.003) ns | 0.159 (0.002) ns | 1.97 |
| Convert `degC` to `K` | 0.301 (0.004) ns | 0.171 (0.002) ns | 1.76 |
| Convert `degF` to `degC` | 0.347 (0.005) ns | 0.490 (0.008) ns | 0.71 |
| Convert `dBm` to `W` | 9.83 (0.19) ns | 9.75 (0.17) ns | 1.01 |
| Convert `W` to `dBm` | 3.52 (0.06) ns | 7.50 (0.10) ns | 0.47 |
| Convert four mixed units to `m` | – | 2.44 (0.04) ns | – |
| Multiply mixed units | – | 2.47 (0.06) ns | – |
| Prepare a sum of mixed units | – | 4.43 (0.09) ns | – |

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
