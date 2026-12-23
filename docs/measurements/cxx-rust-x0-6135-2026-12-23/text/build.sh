#!/bin/bash
# Builds X0.1's two front ends from buster at the pinned commit, at each code placement (docs/commands/wavefront.md,
# "Code placement"). usage: build.sh ENGINE_TREE GENERATED OUT [PAD...]
# ENGINE_TREE is a checkout of PIN with engine.patch applied, GENERATED what gen.py made from it. x0-c and x0-cxx are
# pad 0; x0-c-pN and x0-cxx-pN the others.
set -euo pipefail
PIN=33cbb676e2 # the commit that engine.patch applies to
here=$(cd "$(dirname "$0")" && pwd)
tree=$1 gen=$2 out=$3
shift 3
[ $# -gt 0 ] || set -- 0
: "${CLANG:=clang}" "${JOBS:=4}"
mkdir -p "$out"
# The production driver's flags (tools/wavefront/drivers.flags) for the Zen 5 version. A warning is no error here: the
# lowering is dead code in these builds.
host="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
compile=$(sed -n 's/^buster-wf-cc compile //p' "$tree/tools/wavefront/drivers.flags" | sed 's/-Werror//')
link=$(sed -n 's/^buster-wf-cc link //p' "$tree/tools/wavefront/drivers.flags")
for n in "$@"; do
    [ "$n" = 0 ] && p= || p=-p$n
    pad="$out/pad$n.o"
    $CLANG -DWF_PAD_BYTES="$n" -c "$tree/tools/wavefront/wf_pad.c" -o "$pad"
    for lang in "c" "cxx -DBUSTER_WF_X0_CXX=1"; do
        set -- $lang
        echo "$CLANG $host $compile -w -I$tree/src -I$here -I$gen -DBUSTER_WF_X0=1 ${2:-} -DBUSTER_WF_HOT_PAD_BYTES=$n -c $tree/tools/wavefront/wf_cc.c -o $out/x0-$1$p.o && $CLANG $pad $out/x0-$1$p.o -o $out/x0-$1$p $link && rm $out/x0-$1$p.o"
    done
done | tr '\n' '\0' | xargs -0 -P "$JOBS" -I{} bash -c '{}'
ls -la "$out"
