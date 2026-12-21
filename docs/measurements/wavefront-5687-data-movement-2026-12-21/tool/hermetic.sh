#!/usr/bin/env bash
# hermetic.sh: the three units the 9700X also ran (bp/units.sh), traced with the stage-marked driver and with the lean one.
set -euo pipefail
S=$(cd -- "$(dirname -- "$0")/.." && pwd)
. "$S/bp/units.sh"
mkdir -p /dev/shm/dm
ENG=$(nm "$S/bin/wf-cc-trace" | awk '$3=="eng"{print $1}')
for u in $UNITS; do
    v=args_$u
    "$S/bin/wf-cc" ${!v}
    cp /dev/shm/dm/$u.o /dev/shm/dm/$u.ref.o
    sha256sum /dev/shm/dm/$u.o
    "$S/dl/sde/pinkit/pin" -t "$S/pintool/obj-intel64/memtrace.so" -o "$S/out/h_$u" -slots "$S/harness/slots_wf-cc-trace.txt" -srcslot 0x5f6668 -- "$S/bin/wf-cc-trace" ${!v}
    cmp /dev/shm/dm/$u.o /dev/shm/dm/$u.ref.o
    src=$(perl -ane 'if ($F[1]==0 && hex($F[4])!=24) { $b+=hex($F[8]) if hex($F[8]) < 2**62 } if ($F[1]==9 && hex($F[5])==0x12 && hex($F[6])<2**31) { $b+=hex($F[3]) } END{print $b}' "$S/out/h_$u.sys")
    echo "h_$u src_bytes=$src"
    echo "$src" > "$S/out/h_$u.src"
    "$S/bin/analyze" "$S/out/h_$u" "$S/harness/engine_layout_wf-cc-trace.txt" "$S/harness/tile_layout.txt" "$S/harness/nm_wf-cc-trace.txt" "$ENG" "$src" 60 > "$S/out/h_$u.report.tsv"
done
