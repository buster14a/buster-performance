#!/bin/bash
# Count the driver and its FILE_SCOPE stage from the same Clang assembly.
set -euo pipefail
export LC_ALL=C
: "${WORK:?choose a disposable working directory}"
: "${INPUTS:?point to the pinned Wavefront corpora}"
mkdir -p "$WORK"
here=$(cd "$(dirname "$0")" && pwd)
S=$(realpath "$WORK")
D=$S/offline
I=$(realpath "$INPUTS")
C=$I/corpus
M=$C/libc/musl
mkdir -p "$D" "$S/stat"
arm=$1
test "$arm" != fs && [[ "$arm" =~ ^[A-Za-z0-9_-]+$ ]]
src=$(realpath "${2:-.}")
test -f "$src/src/tests/compiler/driver.c"
clang --version |head -1 |grep -F "clang version 23.1.4"
mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
read -r -a flags < <(sed -n 's/^buster-wf compile //p' "$src/src/buster/app/drivers.flags")
if [[ ${COUNTERS:-assembly} == work || ${COUNTERS:-assembly} == trace ]]; then
    clang "${zen[@]}" "${flags[@]}" -I"$src/src" "$src/src/tests/compiler/driver.c" -no-pie -lm -o "$D/$arm"
    arms=("$arm")
else
    grep -q 'WF_STG_FILE_SCOPE = 5' "$src/src/buster/compiler/engine.h"
    clang "${zen[@]}" "${flags[@]}" -S -fverbose-asm -I"$src/src" "$src/src/tests/compiler/driver.c" -o "$D/$arm.s"
    (
        cd "$D"
        clang -O2 -Wall -Wextra -Werror "$here/blocks.c" -o blocks
        clang -O2 -Wall -Wextra -Werror -c "$here/record.c" -o record.o
        ./blocks "$arm.map" <"$arm.s" >"$arm.block.s"
        clang -no-pie "$arm.s" -lm -o "$S/stat/$arm"
        clang -no-pie "$arm.block.s" record.o -lm -o "$arm"
        bash "$here/stage.sh" "$arm"
    )
    arms=("$arm" "fs-$arm")
fi
base_arm=$arm
export S D I C M
cd "$I/raddebugger/build"
rad=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf
     -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
     -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
clock=('-D__TIME__="12:34:56"' '-D__DATE__="Dec 24 2026"')
for u in raddbg/raddbg_main radbin/radbin_main linker/lnk; do
    n=${u##*/}
    if [[ ${COUNTERS:-assembly} == assembly ]]; then
        "$S/stat/$base_arm" "${rad[@]}" "${clock[@]}" ../src/"$u.c" -o "$S/stat/$base_arm-$n.o"
        cmp "$S/stat/parent-$n.o" "$S/stat/$base_arm-$n.o"
    fi
    for arm in "${arms[@]}"; do
        test ! -e "$D/new.o"
        BLOCKS_OUT="$D/$arm-$n.bin" "$D/$arm" "${rad[@]}" "${clock[@]}" ../src/"$u.c" -o "$D/new.o" >"$D/$arm-$n.log" 2>&1 ||
            { tail -c 768 "$D/$arm-$n.log"; exit 1; }
        mv "$D/new.o" "$D/$arm-$n.o"
        cmp "$S/stat/parent-$n.o" "$D/$arm-$n.o"
        bash "$here/summarize.sh" "$arm" "$n"
    done
done
if [[ ${RAD_ONLY:-0} != 1 ]]; then
    bash "$here/controls.sh" "${arms[@]}"
fi
