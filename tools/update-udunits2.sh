#!/bin/sh
# Copies the headers and the tests of a release of UDUNITS-2, and shows what
# has to be done by hand: new functions, new tests and changes in the database.
# UDUNITS-2 is cloned in compat/UDUNITS-2, which git ignores, the first time.
# Usage: tools/update-udunits2.sh <tag>
set -e
if [ $# -ne 1 ]; then
    sed -n 's/^# Usage/Usage/p' "$0" >&2
    exit 2
fi
tag=$1
cd "$(dirname "$0")/.."
clone=compat/UDUNITS-2
headers="udunits2.h converter.h"

old=$(sed -n 's/.*udunits2\.h .*version \([0-9.]*\)$/\1/p' COPYRIGHT)
new=${tag#v}
if ! echo "$new" | grep -Eqx '[0-9]+(\.[0-9]+)+'; then
    echo "'$tag' is not the tag of a release" >&2
    exit 1
fi
has_tag() {
    git -C "$clone" rev-parse -q --verify "refs/tags/$1" >/dev/null
}
if [ ! -e "$clone/.git" ]; then
    git clone https://github.com/Unidata/UDUNITS-2.git "$clone"
elif ! has_tag "$tag"; then
    git -C "$clone" fetch --tags
fi
for t in "v$old" "$tag"; do
    if ! has_tag "$t"; then
        echo "There is no tag '$t' in $clone" >&2
        exit 1
    fi
done

# All are read before any is replaced
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for f in $headers testUnits.c; do
    git -C "$clone" show "$tag:lib/$f" >"$tmp/$f"
done
for f in $headers; do
    cp "$tmp/$f" compat/include/
done
cp "$tmp/testUnits.c" tests/compat/
for f in COPYRIGHT README.md docs/udunits2.md; do
    sed "s/$(echo "$old" | sed 's/\./\\./g')/$new/g" "$f" >"$tmp/text"
    cat "$tmp/text" >"$f"
done
echo "UDUNITS-2 $old -> $new"

# Names before a parenthesis, except types of pointers to functions
functions() {
    grep -Eo '\b(ut|cv)_[a-z0-9_]+ *\(([^*]|$)' | sed 's/ *(.*//' | sort -u
}
# The preprocessor removes comments. Definitions start at the first column
${CC:-cc} -E -P compat/include/udunits2.h | functions >"$tmp/declared"
grep -h '^[a-z]' compat/src/*.cpp | grep -v '^ut_system::' |
    functions >"$tmp/defined"

echo
echo "== Functions to implement in compat/src =="
comm -23 "$tmp/declared" "$tmp/defined"
echo
echo "== Functions that are not in the headers any more =="
comm -13 "$tmp/declared" "$tmp/defined"
echo
echo "== New tests, not copied =="
git -C "$clone" diff --name-only --diff-filter=A "v$old" "$tag" -- 'lib/test*.c'
echo
echo "== Changes for COPYRIGHT and data/units.yaml =="
git -C "$clone" --no-pager diff "v$old" "$tag" -- COPYRIGHT 'lib/*.xml'
echo
echo "Now build with UDUPP_UDUNITS2, with CUnit installed, and run ctest."
