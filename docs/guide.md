# Guide

A tour of the library by example. In the code, `// ->` shows the value of the expression before it: a number, or the text of a unit. All the examples are run as a test.

## Units

Everything starts with a `udu::System`, which holds the definitions. By default, it has the built-in database.

```cpp
udu::System sys;
udu::Unit km = sys.parse("km"), h = sys.parse("h");
udu::Unit speed = km / h;
speed.str();                              // -> km/h
(speed * h).str();                        // -> km
pow(speed, 2).str();                      // -> km^2/h^2
pow(km, 0.5).str();                       // -> km^(1/2)
```

A `Unit` is a handle: copying it is free, and it is valid as long as its `System`.

There are two ways in which units can be equal: to mean the same, or also to be written alike.

```cpp
sys.parse("N m") == sys.parse("J");                       // -> true
same_expression(sys.parse("N m"), sys.parse("J"));        // -> false
same_expression(sys.parse("km/h"), sys.parse("km h-1"));  // -> true
```

Units are written as they were read. Some functions change that:

```cpp
sys.parse("J").base().str();              // -> kg m^2/s^2
named(sys.parse("kg m^2/s^2")).str();     // -> J
with_symbols(sys.parse("kilometre/second")).str();  // -> km/s
udu::Unit ratio = sys.parse("m/km");
simplify(ratio).str();                    // -> 1
converter(ratio, simplify(ratio))(5);     // -> 0.005
```

The [grammar](grammar.md) describes how units are read.

## Conversions

A `Converter` applies to one value or to an array. Factors are exact until the last step, so results are not affected by the rounding of intermediate values.

```cpp
udu::Converter c = converter(sys.parse("degC"), sys.parse("degF"));
c(100);                                   // -> 212
c.expression("t");                        // -> 1.8*t + 32

std::vector<double> metres = {1, 20, 300}, kilometres(3);
converter(sys.parse("m"), sys.parse("km"))(metres, kilometres);
kilometres[2];                            // -> 0.3
```

Units can be compatible, or not, or be one the reciprocal of the other. The last case is an error unless it is asked for:

```cpp
udu::Unit second = sys.parse("s"), hertz = sys.parse("Hz");
relation(second, hertz) == udu::Relation::reciprocal;  // -> true
udu::ConvertOptions options;
options.allow_reciprocal = true;
converter(second, hertz, options)(4);     // -> 0.25
```

## Errors

Each operation that may fail has two versions. The short one throws `udu::Exception`; the one that starts with `try_` returns a `udu::Result`, which holds a value or an `udu::Error`.

```cpp
udu::Result<udu::Unit> unit = sys.try_parse("metro/s");
bool(unit);                               // -> false
unit.error().message;                     // -> Unknown unit 'metro'.
unit.error().position;                    // -> 0
unit.error().length;                      // -> 5
unit.error().suggestion;                  // -> metre
```

## Temperatures, levels and dates

Some units have their own zero: `degC`, `dBm`, `days since 2000-01-01`. Their values are points, not amounts, and only some operations make sense:

| Operation | Result |
|---|---|
| point − point | difference |
| point ± difference | point |
| point + point | error |
| point × anything | error for levels; for the others, the difference is used |

`Unit::kind()` tells them apart, and `Unit::difference()` gives the unit of their differences.

```cpp
udu::Unit celsius = sys.parse("degC"), kelvin = sys.parse("K");
celsius.kind() == udu::Kind::offset;      // -> true
celsius.difference().str();               // -> delta_degC
sys.parse("dBm").difference().str();      // -> dB
```

`combine()` applies these rules. It does not see the values: it returns the unit of the result, and how to convert each operand before the plain operation.

```cpp
// 20 degC + 10 K
udu::Combined sum = combine(celsius, kelvin, udu::Operation::add);
sum.left(20) + sum.right(10);             // -> 30
sum.unit.str();                           // -> degC

// 20 degC - 10 degC
udu::Combined rest = combine(celsius, celsius, udu::Operation::subtract);
rest.unit.str();                          // -> delta_degC

// 20 degC < 300 K
udu::Combined order = combine(celsius, kelvin, udu::Operation::compare);
order.left(20) < order.right(300);        // -> true
```

Dates are read in the mixed Julian and Gregorian calendar, or in the proleptic Gregorian one with `udu::ParseOptions`:

```cpp
udu::Unit days = sys.parse("days since 2000-01-01");
converter(days, sys.parse("h since 2000-01-05"))(10);  // -> 144
days.origin();                            // -> 2000-01-01
```

## Arrays with one unit per element

`udu::Mixed` is a view of three arrays: the values, an integer for each one, and the distinct units that the integers refer to. The integers start at 0 or at `first_id`.

```cpp
std::vector<double> values = {1, 2, 3};
std::vector<std::int32_t> ids = {0, 1, 0};
std::vector<udu::Unit> units = {sys.parse("km"), sys.parse("s")};
udu::Mixed mixed = {values, ids, units};

// Everything times 2 h
std::vector<double> twos(3, 2.0), out(3);
std::vector<std::int32_t> same(3, 0), out_ids(3);
std::vector<udu::Unit> hour = {sys.parse("h")};
std::vector<udu::Unit> result =
    try_multiply(mixed, {twos, same, hour}, out, out_ids).value();
out[2];                                   // -> 6
out_ids[2];                               // -> 0
result[0].str();                          // -> h km
result[1].str();                          // -> h s
```

## New units

Units can be added to a system from a program, or from a [file](database.md):

```cpp
udu::Definition smoot;
smoot.names = {"smoot"};
smoot.def = "1.702 m";
sys.install(smoot);
converter(sys.parse("kilosmoots"), sys.parse("m"))(1);  // -> 1702

// Without a definition, it is a new dimension.
udu::Definition person;
person.names = {{"person", "people"}};
sys.install(person);
sys.parse("people/km^2").base().str();    // -> person/m^2

sys.load(R"(
format: 1
units:
  - symbols: gal     # it was cm/s^2
    def: 1 gallon
    override: yes
)", "my units");
converter(sys.parse("gal"), sys.parse("L"))(1);  // -> 3.785412
```

What can be read already keeps its meaning, unless the definition says that it overrides it. `install()` returns the identifiers that changed.

```cpp
udu::Definition foot;
foot.symbols = {"ft"};
foot.def = "0.3 m";
sys.try_install(foot).error().code == udu::Errc::already_defined;  // -> true
foot.override_existing = true;
sys.install(foot)[0].identifier;          // -> ft
converter(sys.parse("ft"), sys.parse("m"))(1);  // -> 0.3

// The definition that was there comes back.
sys.remove({"ft"});
converter(sys.parse("ft"), sys.parse("m"))(1);  // -> 0.3048
```

## Text for people

`Unit::str()` gives the canonical text, which can be stored and read again. `udu::Format` changes how it looks:

```cpp
udu::Format format;
format.unicode = true;
sys.parse("W/m2/K").str(format);          // -> W/(K m²)
format.negative_exponents = true;
format.separator = "·";
sys.parse("W/m2/K").str(format);          // -> W·K⁻¹·m⁻²
```

## Threads

The `const` functions of a `System`, and everything that takes units, can be called from several threads at once. Changes to the definitions are safe too: they happen one at a time, and the units that exist keep their meaning.
