#!/bin/bash
# samecode.sh DIR PROGRAM MAIN: the one-file build of the modules against today's
D=$1; P=$2; M=$3; T=/work/trial; cd $D
H="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
SW=$(python3 -I -c "
import json,shlex; print(' '.join(shlex.quote(x) for x in json.load(open('made.json'))['flags']['$P']))")
case $P in buster-ld) F="-O3 $H -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -w";; *) F="$(sed -n "s/^$P compile //p" /work/buster/tools/wavefront/drivers.flags) $H -w";; esac
X='-fno-verbose-asm -S -Wno-builtin-macro-redefined -D__LINE__=1 -D__FILE__=\"file\"'
python3 -I $T/unity.py $D $P
(cd /work/buster && eval clang $F -Isrc -Itools/wavefront $X $M -o $D/today_$P.s) &
eval clang $F $SW -I. $X unity_$P.c -o unity_$P.s 2>&1 | head -${4:-20}; wait
/work/wt-docs/build/check/same-code text --strict $P today_$P.s unity_$P.s | head -40 | cut -c1-200
