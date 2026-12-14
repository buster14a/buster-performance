#!/usr/bin/env bash
# calls.sh COMPILER KIND N SYMBOL...: how many times each SYMBOL is entered in one compile of KIND at N (gdb)
compiler=$1; kind=$2; n=$3; shift 3
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
if [ -f "$here/$kind.c" ]; then cp "$here/$kind.c" "$work/$kind.c"; else "$here/gen" "$kind" "$n" > "$work/$kind.c"; fi
args=()
i=1
for s in "$@"; do args+=(-ex "break $s" -ex "ignore $i 100000000"); i=$((i + 1)); done
BUSTER_EXIT_HELPER=0 timeout -k 2 80 gdb -q -batch "${args[@]}" -ex run -ex 'info breakpoints' --args "$compiler" -c ${PROBE_FLAGS:--w} "$work/$kind.c" -o "$work/out.o" 2>&1 | grep -E "breakpoint already hit|^[0-9]+ +breakpoint" | cut -c1-120
rm -f "$work/$kind.c"
