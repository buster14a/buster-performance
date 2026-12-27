#!/bin/bash
# Called in the extracted census tree. $1 is an empty absolute destination.
set -euo pipefail
export LC_ALL=C
out=$1
mkdir -p "$out"
flags=(-std=gnu17 -Isrc -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2
       -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -Wno-everything)
{
    printf '%s\n' tools/wavefront/wf_opt_cc.c tools/wavefront/wf_driver.c tools/wavefront/wf_opt_b1_test.c
    printf '%s\n' 'src/buster/compiler/main.c -DBUSTER_UNIT=4' 'src/buster/compiler/main.c -DBUSTER_UNIT=3'
    grep -lE '^[a-zA-Z_].*\bmain\(' tools/{ci,wavefront,performance,dco}/*.c | sort
    printf '%s\n' src/buster/compiler/{link*,foreign*,import*,lane*,executable*,inflate*,zstd*}_benchmark.c
    printf '%s\n' tools/wavefront/{wf_fuzz,wf_cc,wf_memtrace_cc}.c
} | awk '!seen[$0]++' > "$out/roots"
i=0
while read -r path options; do
    test -f "$path" || continue
    if [[ $path = tools/wavefront/wf_cc_start.c ]]; then i=$((i+1)); continue; fi
    if [[ $path = tools/performance/capture.c ]]; then options=-D_GNU_SOURCE; fi
    id=$(printf '%03d' "$i")
    i=$((i+1))
    # Preserve the source map. The translator removes line directives after
    # recording the origin of each spelling in the preprocessed file.
    if [[ $path = tools/ci/zen5-capabilities.c ]]; then
        options="-march=x86-64 -mtune=generic"
        flags_backup=("${flags[@]}")
        flags=(-std=gnu17 -Isrc -Wno-everything)
    fi
    printf '%s\t%s\t%s\n' "$id" "$path" "$options"
    clang "${flags[@]}" $options -E "$path" 2>"$out/$id.err" |
        sed -E '/^# [0-9]+ "\//s/"\/[^"]*"/"<system>"/' > "$out/$id.i"
    if [[ $path = tools/ci/zen5-capabilities.c ]]; then flags=("${flags_backup[@]}"); fi
done < "$out/roots"
