#!/usr/bin/env bash
# uips.sh COMPILER LIST PATTERN [extra flags]: user-cycle samples of 8 compiles (one sample per 50,021 cycles) of the list's first unit matching
# PATTERN (-Wall dropped), by symbol; then its user instructions and cycles, and with -w.
compiler=$1; list=$2; pattern=$3; extra=${4:-}
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
line=$(grep -m1 -- "$pattern" "$list")
IFS=$'\t' read -r -a fields <<< "$line"
args=(); skip=0
for ((i = 1; i < ${#fields[@]}; i += 1)); do
    a=${fields[i]}
    if [ "$skip" -eq 1 ]; then skip=0; continue; fi
    case $a in -Wall) ;; -o) skip=1 ;; *) args+=("$a") ;; esac
done
args+=($extra -o "$work/unit.o")
export BUSTER_EXIT_HELPER=0
rm -f "$work/bails.txt"
BUSTER_TEST_TAPE_BAILS=$work/bails.txt taskset -c 2 "$compiler" "${args[@]}" 2>&1 | head -5
echo "bails: $(cat "$work/bails.txt" 2>/dev/null | cut -c1-200)"
for run in 1 2 3 4 5 6 7 8; do
    timeout -k 2 20 perf record -q -e cycles:u -c 50021 -o "$work/perf.$run.data" -- taskset -c 2 "$compiler" "${args[@]}" > /dev/null 2>&1
    timeout -k 2 30 perf script -i "$work/perf.$run.data" -F ip,sym 2>/dev/null
done | awk '{ s[$2] += 1; t += 1 } END { for (k in s) printf "%6d %5.1f%% %s\n", s[k], 100 * s[k] / t, k; printf "%6d total\n", t }' | sort -rn | head -${IPS_TOP:-28}
rm -f "$work"/perf.*.data
timeout -k 2 30 perf stat -r 5 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" "${args[@]}" 2>&1 > /dev/null | grep -E "instructions|cycles"
timeout -k 2 30 perf stat -r 5 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" -w "${args[@]}" 2>&1 > /dev/null | grep -E "instructions|cycles"
