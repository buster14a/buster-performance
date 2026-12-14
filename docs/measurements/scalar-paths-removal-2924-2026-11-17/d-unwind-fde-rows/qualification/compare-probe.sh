#!/usr/bin/env bash
set -euo pipefail

case_dir="$(cd "$(dirname -- "$0")" && pwd)"
cd "$case_dir/fixtures"
flags=(--tier1 -g -O2 -fomit-frame-pointer -fstack-clash-protection -c probe.c)
for variant in base head; do
    taskset -c 2 "$case_dir/compiler-$variant" "${flags[@]}" -o "probe-$variant.o"
    readelf --wide --debug-dump=frames "probe-$variant.o" > "probe-$variant.frames"
    objcopy --dump-section ".eh_frame=probe-$variant.eh_frame" "probe-$variant.o"
done
cmp probe-base.o probe-head.o
cmp probe-base.eh_frame probe-head.eh_frame
cmp probe-base.frames probe-head.frames
sha256sum probe.c probe-base.o probe-head.o probe-base.eh_frame probe-head.eh_frame
cat probe-head.frames
