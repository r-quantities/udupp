#!/bin/sh
# Writes the changes of a release, if its tag, udu.hpp and CHANGELOG.md agree.
# Usage: tools/release-notes.sh <tag>
set -e
if [ $# -ne 1 ]; then
    sed -n 's/^# Usage/Usage/p' "$0" >&2
    exit 2
fi
cd "$(dirname "$0")/.."
fail() {
    echo "$1" >&2
    exit 1
}
field() {
    sed -n "s/^#define UDUPP_VERSION_$1 \"*\([^\" ]*\).*/\1/p" \
        include/udu/udu.hpp
}
version=$(field MAJOR).$(field MINOR).$(field PATCH)$(field SUFFIX)
[ "$1" = "v$version" ] || fail "The tag is $1, but udu.hpp has $version"

title=$(grep -F "## $version (" CHANGELOG.md) ||
    fail "CHANGELOG.md has no section for $version"
echo "$title" | grep -Eqx '## [^ ]+ \([0-9]{4}-[0-9]{2}-[0-9]{2}\)' ||
    fail "CHANGELOG.md has no date for $version"
awk -v title="$title" '
    /^## / { inside = $0 == title; next }
    inside && (started || NF) { started = 1; print }' CHANGELOG.md |
    # A release has no relative links
    sed "s#](\([^):]*\))#](https://github.com/r-quantities/udupp/blob/$1/\1)#g"
