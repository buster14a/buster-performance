#!/bin/bash
# Build the isolated diagnostic controls in a fresh directory, from buster's root.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
d=$(realpath -m "$1")
mkdir "$d"
mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
build() {
    local arm=$1 driver=$2 src=$3 level=$4
    local f=src/buster/app/drivers.flags
    local -a opts link
    read -r -a opts < <(sed -n "s/^buster-$driver compile //p" "$f")
    read -r -a link < <(sed -n "s/^buster-$driver link //p" "$f")
    bash "$here/../prototypes/reconstruct.sh" "$arm" "$d/$arm" >"$d/$arm.list"
    clang "${zen[@]}" "${opts[@]}" "$level" -I"$d/$arm/src" "$d/$arm/src/$src" "${link[@]}" -o "$d/$arm-$driver"
}
build controlcert cc buster/app/cc.c -O1
build qmutant wf tests/compiler/driver.c -O0
if "$d/qmutant-wf" --test >"$d/mutant.log" 2>&1; then
    echo "expected the mutated signature check to fail" >&2
    exit 1
else
    test "$?" -lt 128
fi
grep -Fq 'wf_test_decl_phrase_parity: text 8, tile target 0, g11:' "$d/mutant.log"
grep -Fq 'parameter 1: words 100017 and 2' "$d/mutant.log"
grep -E 'phrase_parity|^  parameter 1: words' "$d/mutant.log"
