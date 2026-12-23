#!/bin/bash
# Builds buster-wf-cxx at each code placement (docs/commands/wavefront.md, "Timing and code placement").
# usage: build.sh BUSTER_TREE OUT [PAD...]. cxx is pad 0, cxx-pN the others.
set -euo pipefail
tree=$1 out=$2
shift 2
[ $# -gt 0 ] || set -- 0 528 1056 1584 2112 2640 3168 3696
: "${CLANG:=clang}" "${JOBS:=4}"
mkdir -p "$out"
host="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
compile=$(sed -n 's/^buster-wf-cxx compile //p' "$tree/tools/wavefront/drivers.flags")
link=$(sed -n 's/^buster-wf-cxx link //p' "$tree/tools/wavefront/drivers.flags")
for n in "$@"; do
    [ "$n" = 0 ] && p= || p=-p$n
    $CLANG -DWF_PAD_BYTES="$n" -c "$tree/tools/wavefront/wf_pad.c" -o "$out/pad$n.o"
    echo "cd $tree && $CLANG $host $compile -Isrc -DBUSTER_WF_HOT_PAD_BYTES=$n -c tools/wavefront/wf_cxx.c -o $out/cxx$p.o && $CLANG $out/pad$n.o $out/cxx$p.o -o $out/cxx$p $link && rm $out/cxx$p.o $out/pad$n.o"
done | tr '\n' '\0' | xargs -0 -P "$JOBS" -I{} bash -c '{}'
sha256sum "$out"/cxx*
