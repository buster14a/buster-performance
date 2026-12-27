#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
name=$1
n=$2
x=$name-$n
mapfile -d '' -t zen <zen5
read -r -a flags < <(sed -n 's/^buster-wf-cc compile //p' "$ROOT/tools/wavefront/drivers.flags")
read -r -a link < <(sed -n 's/^buster-wf-cc link //p' "$ROOT/tools/wavefront/drivers.flags")
src=src/$name
ccfile=$ROOT/tools/wavefront/wf_cc.c
if test -f "$src/tools/wavefront/wf_cc.c"; then ccfile="$src/tools/wavefront/wf_cc.c"; fi
cmd=(clang "${zen[@]}" "${flags[@]}" -DBUSTER_WF_HOT_PAD_BYTES="$n" -I"$src/src" -I"$ROOT/src" -I"$ROOT/tools/wavefront" -I"$REC")
clang -DWF_PAD_BYTES="$n" -c "$ROOT/tools/wavefront/wf_pad.c" -o "asm/$x-pad.o"
if test "$name" = od; then
    "${cmd[@]}" -c "$ccfile" -o "asm/$x.o"
    clang "asm/$x-pad.o" "asm/$x.o" -o "pads/$x" "${link[@]}"
else
    "${cmd[@]}" -S "$ccfile" -o "asm/$x.s"
    for i in {0..10}; do
        clang "${zen[@]}" -Wno-unused-command-line-argument "asm/$x-pad.o" "asm/$x.s" -o "pads/$x" "${link[@]}"
        if bin/align "pads/od-$n" "pads/$x" "asm/$x.s" "asm/$x.next"; then break; else test $? = 3; fi
        mv "asm/$x.next" "asm/$x.s"
        test "$i" -lt 10
    done >"data/$x.shifts"
fi
sha256sum "pads/$x"
