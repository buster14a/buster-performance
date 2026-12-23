#!/bin/bash
# Builds X0.1's two front ends from buster at the pinned commit. usage: build.sh ENGINE_TREE GENERATED OUT
# ENGINE_TREE is a checkout of PIN with engine.patch applied, GENERATED what gen.py made from it.
set -euo pipefail
PIN=33cbb676e2 # the commit that engine.patch applies to
here=$(cd "$(dirname "$0")" && pwd)
tree=$1 gen=$2 out=$3
: "${CLANG:=clang}"
mkdir -p "$out"
# The production driver's flags (tools/wavefront/drivers.flags) for the Zen 5 version. A warning is no error here: the
# lowering is dead code in these builds.
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
compile=$(sed -n 's/^buster-wf-cc compile //p' "$tree/tools/wavefront/drivers.flags" | sed 's/-Werror//')
link=$(sed -n 's/^buster-wf-cc link //p' "$tree/tools/wavefront/drivers.flags")
build() { $CLANG "${host[@]}" $compile -w -I"$tree/src" -I"$here" -I"$gen" -DBUSTER_WF_X0=1 "${@:2}" "$tree/tools/wavefront/wf_cc.c" -o "$out/$1" $link; }
build x0-c &
build x0-cxx -DBUSTER_WF_X0_CXX=1 &
wait
ls -la "$out"/x0-c "$out"/x0-cxx
