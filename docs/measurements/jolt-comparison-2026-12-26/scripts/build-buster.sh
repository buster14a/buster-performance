#!/bin/bash
# Build the shipping wavefront drivers and buster-ld from a checkout, with the project's own flag lists.
# usage: build-buster.sh REPO OUTDIR
set -euo pipefail
repo=$1; out=$2; mkdir -p "$out"; cd "$repo"
export BUSTER_TOOLCHAIN=${BUSTER_TOOLCHAIN:-path}
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
[ "${#host[@]}" -gt 5 ]
printf '%s ' "${host[@]}" > "$out/host-flags.txt"
clang --version | head -1 > "$out/clang.txt"
git rev-parse HEAD > "$out/revision.txt"
drv() { local d=$1 src=$2; local c l
    c=$(grep "^$d compile" tools/wavefront/drivers.flags | cut -d' ' -f3-)
    l=$(grep "^$d link" tools/wavefront/drivers.flags | cut -d' ' -f3-)
    clang "${host[@]}" $c -Isrc "$src" -o "$out/$d" $l; }
drv buster-wf-cc tools/wavefront/wf_cc.c & a=$!
drv buster-wf-opt tools/wavefront/wf_opt_cc.c & b=$!
drv buster-wf tools/wavefront/wf_driver.c & c=$!
clang -O3 "${host[@]}" -DBUSTER_HOST_STATIC=1 -static -Wl,--wrap=__register_frame_info,--wrap=__deregister_frame_info \
    -Wl,-e,buster_ld_entry -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -Wall -Werror -Isrc \
    src/buster/compiler/buster_ld.c -o "$out/buster-ld" -lm -ldl & d=$!
wait $a; wait $b; wait $c; wait $d
ls -la "$out"
