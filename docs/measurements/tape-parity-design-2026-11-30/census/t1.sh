#!/bin/bash
# One unit's Tier 1 report: FILE status functions tier1 unsupported fallbacks
f=$1
out=$(timeout 120 ./build/compiler --tier1 --tier1-report -c "$f" -o /dev/null 2>&1 < /dev/null)
st=$?
line=$(printf '%s\n' "$out" | grep '^tier1	' | head -1)
get() { printf '%s\n' "$line" | tr '\t' '\n' | sed -n "s/^$1=//p" | head -1; }
printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$f" "$st" "$(get functions)" "$(get tier1)" "$(get unsupported)" "$(get fallbacks)"
