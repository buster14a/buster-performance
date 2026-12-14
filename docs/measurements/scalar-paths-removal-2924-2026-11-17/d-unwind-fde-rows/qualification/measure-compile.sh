#!/usr/bin/env bash
set -euo pipefail

case_dir="$(cd "$(dirname -- "$0")" && pwd)"
source_file="$1"
status=0
src="$case_dir/fixtures/$source_file"
run_dir="$case_dir/timing/${source_file%.c}"
mkdir -p "$run_dir"
cd "$run_dir"
flags=(--tier1 -g -O2 -fomit-frame-pointer -fstack-clash-protection -c "$src")
for variant in base head; do
    taskset -c 2 "$case_dir/compiler-$variant" "${flags[@]}" -o "$variant.o"
done
cmp base.o head.o
sha256sum "$src" base.o head.o
echo 'source workload CFI:'
readelf --wide --debug-dump=frames head.o > candidate-frames.txt
printf 'FDEs %s\n' "$(grep -c ' FDE ' candidate-frames.txt)"
printf 'CFAs in r11 %s\n' "$(grep -c 'DW_CFA_def_cfa: r11' candidate-frames.txt || true)"
cat /proc/loadavg >&2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
taskset -c 2 "$case_dir/compiler-base" time-runs --copies 3 --runs 11 --warmups 3 --directory "$run_dir" \
    --build base "$case_dir/compiler-base" --build head "$case_dir/compiler-head" \
    --build base-again "$case_dir/compiler-base" --build head-again "$case_dir/compiler-head" --list \
    "${flags[@]}" -o timed.o || status=$?
cat /proc/loadavg >&2
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8 >&2
exit "$status"
