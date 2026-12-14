#!/usr/bin/env bash
# ips.sh COMPILER KIND N [flags]: user-cycle samples of one compile by symbol and 64-byte offset bucket
compiler=$1; kind=$2; n=$3; flags=${4:--w}
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
if [ -f "$here/$kind.c" ]; then cp "$here/$kind.c" "$work/$kind.c"; else "$here/gen" "$kind" "$n" > "$work/$kind.c"; fi
BUSTER_EXIT_HELPER=0 timeout -k 2 40 perf record -q -e cycles:u -c 20011 -o "$work/perf.data" -- taskset -c 2 "$compiler" -c $flags "$work/$kind.c" -o "$work/out.o" > /dev/null 2>&1
timeout -k 2 60 perf script -i "$work/perf.data" -F ip,sym,symoff 2>/dev/null | awk '{ split($2, p, "+"); off = strtonum(p[2]); printf "%s+0x%x\n", p[1], int(off / 256) * 256 }' | sort | uniq -c | sort -rn | head -${IPS_TOP:-25}
rm -f "$work/$kind.c" "$work/perf.data"
