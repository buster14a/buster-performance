#!/bin/bash
set -euo pipefail
campaign=$(cd "$(dirname "$0")" && pwd)
report="$campaign/complete"
mkdir -p "$report"
clang_dir="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378"
export PATH="$clang_dir/bin:$PATH"
export LD_LIBRARY_PATH="$clang_dir/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export BUSTER_CLANG_RESOURCE_DIR="$clang_dir/lib/clang/23"
export EXCLUSIVE_OWNER=Codex-3453-COMDAT EXCLUSIVE_TITLE='Qualify COMDAT fixup batching on native Release'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
export LC_ALL=C
lock="$HOME/buster-fast-bench/exclusive.sh"
base="$campaign/compiler-base"
head="$campaign/compiler-head"
sha256sum "$base" "$head" "$campaign/comdat-v9.patch" "$campaign/complete-link.c" > "$report/inputs.sha256"
cd "$campaign/tree"
"$lock" timeout -k 5 180 taskset -c 2 "$head" test-bind --cross-check > "$report/test-bind.log" 2>&1
"$lock" timeout -k 5 120 taskset -c 2 "$head" test-snapshot > "$report/test-snapshot.log" 2>&1
if command -v gdb >/dev/null; then
    export XDG_CACHE_HOME="$report/gdb-cache"
    "$lock" timeout -k 5 90 taskset -c 2 gdb -q -nx -batch -ex 'set pagination off' -ex 'set print thread-events off' \
        -ex 'break bind_join_record_fixups' -ex run -ex 'bt 6' -ex 'print count' --args "$head" --no-tape -static -o "$report/probe" "$campaign/complete-link.c" \
        > "$report/reach.log" 2>&1 || true
fi
for side in base head; do
    export XDG_CACHE_HOME="$report/cache-$side"
    binary="$campaign/compiler-$side"
    "$lock" timeout -k 5 90 taskset -c 2 "$binary" --no-tape -static -o "$report/$side" "$campaign/complete-link.c" \
        > "$report/$side.warm.stdout" 2> "$report/$side.warm.stderr"
    "$lock" timeout -k 5 20 taskset -c 2 "$report/$side" > "$report/$side.program.stdout" 2> "$report/$side.program.stderr"
    readelf -W -S -l -r "$report/$side" > "$report/$side.elf.txt"
    sha256sum "$report/$side" >> "$report/outputs.sha256"
done
for field in warm.stdout warm.stderr program.stdout program.stderr elf.txt; do
    cmp "$report/base.$field" "$report/head.$field"
done
cmp "$report/base" "$report/head"
for round in 1 2 3 4 5; do
    order=(base head)
    if (( round % 2 == 0 )); then order=(head base); fi
    for side in "${order[@]}"; do
        export XDG_CACHE_HOME="$report/cache-$side"
        name="$report/$round-$side"
        binary="$campaign/compiler-$side"
        "$lock" timeout -k 5 90 taskset -c 2 bash -c '
            report=$1; shift
            { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15; cat /proc/loadavg; } > "$report.host"
            perf stat -x, -e cycles:u,instructions:u -o "$report.csv" -- "$@" > "$report.stdout" 2> "$report.stderr"
            status=$?
            { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15; cat /proc/loadavg; } >> "$report.host"
            exit "$status"
        ' _ "$name" "$binary" --no-tape -static -o "$report/$side" "$campaign/complete-link.c"
    done
    for field in stdout stderr; do
        cmp "$report/$round-base.$field" "$report/$round-head.$field"
    done
    cmp "$report/base" "$report/head"
done
printf '%s\n' 'Native binding tests, snapshot tests and five paired complete links passed.'
