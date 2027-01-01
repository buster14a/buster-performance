#!/bin/bash
# record.sh TREE NAME ARGS...: writes the recordings of one compile, which pipe4 and decl read, to ${DATA:-/dev/shm/wf-design}/NAME.*
# TREE is a scratch copy of buster's main at 9d4cb47a9 with hooks.patch applied (git apply). ARGS are those of the compile, with -o.
set -e
tree=$1 name=$2; shift 2
out=${DATA:-/dev/shm/wf-design}; mkdir -p "$out"
here=$PWD
cd "$tree"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a compile < <(sed -n "s/^buster-wf compile //p" src/buster/app/drivers.flags)
read -r -a link < <(sed -n "s/^buster-wf link //p" src/buster/app/drivers.flags)
[ -x "$out/wf-val" ] || clang "${host[@]}" "${compile[@]}" -Isrc -DWFX src/tests/compiler/driver.c -o "$out/wf-val" "${link[@]}"
cd "$here"
"$out/wf-val" "$@" --record "$out/$name.wfr"     # tokens, symbols and types of every function body: buster's own recorder
WFX_OUT="$out/$name" "$out/wf-val" "$@"           # the values of names and constants (.val), members (.mem), arrays (.arr), today's micro-ops (.mops), what locals are bound to (.loc)
