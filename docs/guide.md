# Guide

A tour of the library by example. In the code, `// ->` shows the value of the expression before it: a number, or the text of a unit. All the examples are run as a test, in the order of the page: some use variables of the previous ones.

The library has a single header. The [README](../README.md#building) explains how to build it and how to use it in a project.

```cpp
#include <udu/udu.hpp>
```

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

Units are written as they were read. Only identical factors are combined, as the hours above. To go further, see [SI units](#si-units) and [simplification](#simplification).

The parts of a unit are available too, as they were written:

```cpp
udu::Unit heat = sys.parse("5 J/(kg K)");
heat.numerator().str();                   // -> 5 J
heat.denominator().str();                 // -> K kg
heat.coefficient().above;                 // -> 5
heat.terms()[0].symbol == "J";            // -> true
heat.terms()[1].exponent == udu::Rational(-1);  // -> true
```

The [grammar](grammar.md) describes how units are read. A number that divides takes the next factor with it, as people write it. `ParseOptions::strict` reads strictly from left to right instead:

```cpp
sys.parse("ml/min/1.73 m^2").str();       // -> ml/(1.73 m^2 min)
sys.parse("ml/min/1.73 m^2", {.strict = true}).str();  // -> m^2 ml/(1.73 min)
```

## Names and symbols

Most units can be written with a name or with a symbol, and both mean the same:

| | Names | Symbols |
|---|---|---|
| Examples | `metre`, `meter`, `foot` | `m`, `ft`, `°C` |
| Upper and lower case | the same: `Metre` | different: `Pa` is a pascal, and `pa` a picoare |
| Plural | yes: `metres`, `feet` | no |
| With a prefix | `kilometre` | `km` |

A unit keeps the text that was read, so a name and its symbol are equal, but not the same expression. In a product, they are different factors and are not combined:

```cpp
udu::Unit name = sys.parse("metres"), symbol = sys.parse("m");
name == symbol;                           // -> true
same_expression(name, symbol);            // -> false
(name * symbol).str();                    // -> m metres
```

`with_symbols()` writes a unit with the preferred symbols of its definitions. The meaning is the same, so there are no values to convert. Use it to have a uniform text, for example for the labels of a plot, or before comparing expressions:

```cpp
with_symbols(sys.parse("kilometres/second")).str();  // -> km/s
with_symbols(name * symbol).str();        // -> m^2
same_expression(with_symbols(name), symbol);  // -> true
with_symbols(sys.parse("degC")).str();    // -> °C
with_symbols(sys.parse("fortnight")).str();  // -> fortnight
```

`with_names()` does the opposite, with names in singular:

```cpp
with_names(sys.parse("km/s")).str();      // -> kilometer/second
with_names(sys.parse("dBm")).str();       // -> dBm
```

What a unit does not have cannot be used: `fortnight` has no symbol, and `dBm` has no name.

`with_symbols()` and `with_names()` change how each factor is written, and `named()`, described [below](#si-units), replaces the whole unit by another one: `N m` stays as it is with `with_symbols()`, and is `J` with `named()`.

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

Units can be compatible, or not, or be one the reciprocal of the other. The last case is an [error](#errors) unless it is asked for:

```cpp
udu::Unit second = sys.parse("s"), hertz = sys.parse("Hz");
relation(second, hertz) == udu::Relation::reciprocal;  // -> true
converter(second, hertz, {.allow_reciprocal = true})(4);  // -> 0.25
```

## SI units

`Unit::base()` gives the unit written with base units only. In the built-in database, they are those of the SI (m, kg, s, A, K, mol and cd) and the radian. The unit is a different one, so the values have to be converted too:

```cpp
udu::Unit pressure = sys.parse("psi"), si = pressure.base();
si.str();                                 // -> kg/(m s^2)
converter(pressure, si)(2);               // -> 13789.5145863367
```

`named()` looks for a unit with a symbol that means exactly the same. After `base()`, it gives the SI unit with its own name, if there is one. The values are the same in both:

```cpp
named(si).str();                          // -> Pa
named(sys.parse("kW h").base()).str();    // -> J
named(sys.parse("km/h").base()).str();    // -> m/s
```

The name depends only on the meaning, not on the quantity that is measured: a torque in `N m` becomes `J`, and any `1/s` becomes `Hz`.

Units with [their own zero](#temperatures-levels-and-dates) have a base unit too, and the converter takes the zero into account:

```cpp
udu::Unit fahrenheit = sys.parse("degF");
fahrenheit.base().str();                  // -> K
converter(fahrenheit, fahrenheit.base())(32);  // -> 273.15
named(sys.parse("dBm").base()).str();     // -> W
```

`describe()` gives the size of a unit in base units as text, to show what it is:

```cpp
describe(sys.parse("km"));                // -> 1000 m
describe(sys.parse("ft/min"));            // -> 0.00508 m/s
```

## Simplification

`simplify()` cancels the factors with the same dimension, and leaves the others as they were written. When the factors are of different size, as m and km, the values change. The converter between both units has the factor:

```cpp
udu::Unit slope = sys.parse("m/km");
simplify(slope).str();                    // -> 1
converter(slope, simplify(slope))(5);     // -> 0.005

udu::Unit distance = sys.parse("km h/s");
simplify(distance).str();                 // -> km
converter(distance, simplify(distance))(2);  // -> 7200
```

It compares the factors one by one, and does not look for relations between different dimensions. In `J/N` there is nothing to cancel, nor in `L/m^2`, but `base()` reduces both to metres:

```cpp
simplify(sys.parse("J/N")).str();         // -> J/N
sys.parse("J/N").base().str();            // -> m
simplify(sys.parse("L/m^2")).str();       // -> L/m^2
sys.parse("L/m^2").base().str();          // -> m
```

The three functions together:

| Function | Result for `kW h/s` | Values |
|---|---|---|
| `simplify(u)` | `kW` | may change |
| `u.base()` | `kg m^2/s^3` | may change |
| `named(u.base())` | `W` | as with `base()` |

## Errors

Each operation that may fail has two versions. The short one throws `udu::Exception`; the one that starts with `try_` returns a `udu::Result`, which holds a value or a `udu::Error`.

```cpp
udu::Result<udu::Unit> unit = sys.try_parse("metro/s");
bool(unit);                               // -> false
unit.error().message;                     // -> Unknown unit 'metro'.
unit.error().position;                    // -> 0
unit.error().length;                      // -> 5
unit.error().suggestion;                  // -> metre
```

The position and the length, in bytes, point at the part of the text that is wrong. The code tells the kind of error, without having to read the message:

```cpp
try {
    converter(sys.parse("m"), sys.parse("s"));
} catch (const udu::Exception& e) {
    e.error().message;  // -> The units measure different quantities: cannot convert m into s.
    e.error().code == udu::Errc::not_convertible;  // -> true
}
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

Dates are read in the mixed Julian and Gregorian calendar, or in the proleptic Gregorian one with `ParseOptions::calendar`:

```cpp
udu::Unit days = sys.parse("days since 2000-01-01");
converter(days, sys.parse("h since 2000-01-05"))(10);  // -> 144
days.origin();                            // -> 2000-01-01
```

## Logarithms

A level, such as `dBm`, is the logarithm of a quantity over a reference. It converts to and from any unit of that quantity:

```cpp
udu::Unit dBm = sys.parse("dBm"), watt = sys.parse("W");
converter(dBm, watt)(30);                 // -> 1
converter(sys.parse("mW"), dBm)(100);     // -> 20
converter(dBm, watt).expression();        // -> 0.001*10^(0.1*x)
```

The levels of voltage (`dBV`) and of sound pressure (`dB_SPL`) are those of the square of the quantity, which is proportional to the power. So 20 dBV are 100 V², and V cannot be converted to dBV:

```cpp
converter(sys.parse("dBV"), sys.parse("V^2"))(20);  // -> 100
bool(try_converter(sys.parse("V"), sys.parse("dBV")));  // -> false
```

`log()` gives the unit of the logarithm of some values, and `exp()` goes back. They return only the unit: the values are computed as usual, with `std::log10()` here.

```cpp
udu::Unit level = log(sys.parse("mW"), 10);
level.str();                              // -> lg(re mW)
converter(level, dBm)(2);                 // -> 20
exp(level, 10).str();                     // -> mW
```

The base of `exp()` must be that of the unit. For a level in any base, `converter(u, u.base())` gives the values of the quantity.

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
    multiply(mixed, {twos, same, hour}, out, out_ids);
out[2];                                   // -> 6
out_ids[2];                               // -> 0
result[0].str();                          // -> h km
result[1].str();                          // -> h s
```

There are functions to convert, multiply, divide and combine, with the rules of the sections above. Conversions go to a single unit, or to that of each element of another `Mixed`. An element can have no unit, with the id `udu::missing_id`; its result is NaN.

```cpp
std::vector<double> lengths = {1, 2, 3};
std::vector<std::int32_t> which = {0, 1, udu::missing_id};
std::vector<udu::Unit> choices = {sys.parse("km"), sys.parse("mi")};
udu::convert({lengths, which, choices}, sys.parse("m"), out);
out[1];                                   // -> 3218.688
out[2] != out[2];                         // -> true
```

`udu::normalize()` removes the units that are repeated or not used, and changes the ids to match.

## Looking up definitions

`System::lookup()` tells how an identifier is read, and where its definition comes from:

```cpp
udu::Lookup found = sys.lookup("kN");
found.prefix == "k";                      // -> true
found.entry->definition.names[0].singular;  // -> newton
found.entry->definition.description.substr(0, 13);  // -> unit of force
found.entry->origin;                      // -> built-in
sys.lookup("metro").entry == nullptr;     // -> true
```

An exact match goes before a prefix, and `hidden` is the reading that lost: `Pa` is a pascal, but it could be a peta-are.

```cpp
sys.lookup("Pa").hidden->definition.names[0].singular;  // -> are
```

`System::entries()` and `System::prefixes()` return all the definitions, for example to list them or to search in them.

## New units

Units can be added to a system from a program, or from a [file](database.md):

```cpp
sys.install(udu::Definition{.names = {"smoot"}, .def = "1.702 m"});
converter(sys.parse("kilosmoots"), sys.parse("m"))(1);  // -> 1702

// Without a definition, it is a new dimension.
sys.install(udu::Definition{.names = {{"person", "people"}}});
sys.parse("people/km^2").base().str();    // -> person/m^2

sys.load(R"(
format: 1
units:
  - symbols: gal     # it was cm/s^2
    def: 1 gallon
    override: yes
)", "my units");
converter(sys.parse("gal"), sys.parse("L"))(1);  // -> 3.785411784
```

`load_file()` does the same with the path of a file, and also reads the XML files of udunits2. `install()` takes a list too, whose definitions can depend on each other. To start without any unit, use `udu::System::empty()`.

What can be read already keeps its meaning, unless the definition says that it overrides it. `install()` returns the identifiers that changed.

```cpp
udu::Definition foot = {.symbols = {"ft"}, .def = "0.3 m"};
sys.try_install(foot).error().code == udu::Errc::already_defined;  // -> true
foot.override_existing = true;
sys.install(foot)[0].identifier;          // -> ft
converter(sys.parse("ft"), sys.parse("m"))(1);  // -> 0.3

// Only what was installed can be removed. The definition that was there comes
// back.
sys.installed("ft");                      // -> true
sys.remove({"ft"});
converter(sys.parse("ft"), sys.parse("m"))(1);  // -> 0.3048
```

## Text for people

`Unit::str()` gives the canonical text, which can be stored and read again. `udu::Format` changes how it looks:

```cpp
sys.parse("W/m2/K").str({.unicode = true});  // -> W/(K m²)
udu::Format format = {
    .unicode = true, .negative_exponents = true, .separator = "·"};
sys.parse("W/m2/K").str(format);          // -> W·K⁻¹·m⁻²
```

It can also write exponents without `^`, and put quotes around each symbol. Not every format can be read again, so keep the canonical text for storage.

## Threads

The `const` functions of a `System`, and everything that takes units, can be called from several threads at once. Changes to the definitions are safe too: they happen one at a time, and the units that exist keep their meaning.

## Memory

A `System` keeps every unit that it has made until it is destroyed. That is why a `Unit` is only a pointer, and why reading the same text again is fast. The price is that its memory grows with each different text, by about 1 kB, and with each change of the definitions, by some tens of kB with the built-in database.

A program that reads a few thousand different units does not notice it. There are two cases to think about:

- **Texts that come from outside**, without a limit. Use a system only for them, and replace it from time to time. The units of the old one are not valid any more, so keep their `str()`.
- **Many new units.** One call to `install()` with all of them changes the definitions once.
