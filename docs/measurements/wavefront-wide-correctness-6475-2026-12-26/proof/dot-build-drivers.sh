#!/bin/bash
set -euo pipefail
export PATH="$HOME/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin:$PATH"
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
one() {
    local driver=$1 src=$2
    local -a cf lf
    read -ra cf <<<"$(awk -v d="$driver" '$1==d&&$2=="compile" {$1=$2="";print}' tools/wavefront/drivers.flags)"
    read -ra lf <<<"$(awk -v d="$driver" '$1==d&&$2=="link" {$1=$2="";print}' tools/wavefront/drivers.flags)"
    clang "${host[@]}" "${cf[@]}" -Isrc "$src" -o "build/$driver" "${lf[@]}"
}
one buster-wf-cc tools/wavefront/wf_cc.c >build/dot-cc.log 2>&1 &
a=$!
one buster-wf-opt tools/wavefront/wf_opt_cc.c >build/dot-opt.log 2>&1 &
b=$!
wait "$a"
wait "$b"
