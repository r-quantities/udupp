#!/bin/sh
# Tests of the command line. Usage: cli.sh <udu>
udu=$1
failed=0
check() { # expected status, expected output, arguments
    status=$1 expected=$2
    shift 2
    got=$("$udu" "$@" 2>/dev/null </dev/null)
    code=$?
    got=$(printf '%s' "$got" | tr -d '\r') # Windows
    if [ "$got" != "$expected" ] || [ $code -ne "$status" ]; then
        printf 'udu %s\n  got (%s):\n%s\n' "$*" "$code" "$got"
        printf '  expected (%s):\n%s\n' "$status" "$expected"
        failed=1
    fi
}
check 0 "    1 km/h = 0.277777777777778 m/s
    x/(m/s) = 0.277777777777778*(x/(km/h))" -H km/h -W m/s
check 0 "    20 degC = 68 degF
    x/degF = 1.8*(x/degC) + 32" -H "20 degC" -W degF
check 0 "    1 m = 0.5 (2 m)
    x/(2 m) = 0.5*(x/m)" -H m -W "2 m"
check 0 "    1 1/2 m = 0.5 m
    x/m = 0.5*(x/(1/2 m))" -S -H "1/2 m" -W m
check 1 "" -H "1/2 m" -W m
check 0 "    kg/s^3" -H W/m2 -W ""
check 0 "    kg/s³" -U -H W/m2 -W ""
check 0 "    K @ 273.15" -H degC -W ""
check 0 "    293.15 K" -H "20 degC" -W ""
check 0 "    4 ms = 250 Hz
    x/Hz = 1000/(x/ms)" -R -H "4 ms" -W Hz
check 0 "    20 dBm = 0.1 W
    x/W = 0.001*10^(0.1*(x/dBm))" -H "20 dBm" -W W
check 0 "    0.1 lg(re 0.001 kg m^2/s^3)" -H dBm -W ""
check 0 "    0.1 lg(re 1)" -H dB -W ""
check 0 "    2 ln(re m)" -H "(1/0.5) ln(re m)" -W ""
check 0 "    0 days since 2000-01-01 = 24 (h since 1999-12-31)
    x/(h since 1999-12-31) = 24*(x/(days since 2000-01-01)) + 24" \
    -H "0 days since 2000-01-01" -W "h since 1999-12-31"
check 0 "    86400 s since 2000-01-01 07:00" \
    -H "days since 2000-01-01 12:00 +5" -W ""
check 1 "" -H s -W Hz
check 1 "" -H m -W s
check 1 "" -H "kg m -2" -W m
check 1 "" -H m -W m /nonexistent
version=$("$udu" --version | tr -d '\r')
if ! echo "$version" | grep -Eqx 'udu [0-9]+\.[0-9]+\.[0-9]+(-dev)?'; then
    printf 'udu --version: %s\n' "$version"
    failed=1
fi
check 2 "" -L
check 2 "" -H
got=$(printf 'foo\nkm\nbar foo\nm\n\n2 h\nmin\n' | "$udu" 2>/dev/null)
code=$?
got=$(printf '%s' "$got" | tr -d '\r')
expected="    1 km = 1000 m
    x/m = 1000*(x/km)
    2 h = 120 min
    x/min = 60*(x/h)"
if [ "$got" != "$expected" ] || [ $code -ne 1 ]; then
    printf 'interactive: %s\n%s\n' "$code" "$got"
    failed=1
fi
exit $failed
