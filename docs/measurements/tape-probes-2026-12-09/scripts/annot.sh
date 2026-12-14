#!/usr/bin/env bash
# annot.sh COMPILER KIND N SYMBOL [flags]: the hottest instructions of SYMBOL in one compile of KIND at N
compiler=$1; kind=$2; n=$3; symbol=$4; flags=${5:--w}
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
if [ -f "$here/$kind.c" ]; then cp "$here/$kind.c" "$work/$kind.c"; else "$here/gen" "$kind" "$n" > "$work/$kind.c"; fi
BUSTER_EXIT_HELPER=0 timeout -k 2 40 perf record -q -e cycles:u -c 20011 -o "$work/perf.data" -- taskset -c 2 "$compiler" -c $flags "$work/$kind.c" -o "$work/out.o" > /dev/null 2>&1
nm -S --size-sort "$compiler" | grep -w "$symbol" | head -3
timeout -k 2 60 perf annotate -i "$work/perf.data" --stdio -s "$symbol" 2>/dev/null | grep -v '^\s*0.00' | awk '$1+0 >= 0.8' | sort -rn | head -${ANNOT_TOP:-40}
rm -f "$work/$kind.c" "$work/perf.data"
