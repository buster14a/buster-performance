#!/bin/bash
set -euo pipefail
campaign=$(cd "$(dirname "$0")" && pwd)
report="$campaign/cold-links"
mkdir -p "$report"
clang_dir="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378"
export PATH="$clang_dir/bin:$PATH"
export LD_LIBRARY_PATH="$clang_dir/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export BUSTER_CLANG_RESOURCE_DIR="$clang_dir/lib/clang/23"
export EXCLUSIVE_OWNER=Codex-3453-COMDAT EXCLUSIVE_TITLE='Compare cold static links that reach COMDAT fixup batching'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
export LC_ALL=C
lock="$HOME/buster-fast-bench/exclusive.sh"
base="$campaign/compiler-base"
head="$campaign/compiler-head"
sha256sum "$base" "$head" "$campaign/comdat-v9.patch" "$campaign/complete-link.c" > "$report/inputs.sha256"
cd "$campaign/tree"
for round in 1 2 3 4 5; do
    order=(base head)
    if (( round % 2 == 0 )); then order=(head base); fi
    for side in "${order[@]}"; do
        name="$report/$round-$side"
        cache=$(mktemp -d "$report/cache-$round-$side.XXXXXXXX")
        binary="$campaign/compiler-$side"
        "$lock" timeout -k 5 90 taskset -c 2 bash -c '
            report=$1; cache=$2; shift 2
            export XDG_CACHE_HOME="$cache"
            { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15; cat /proc/loadavg; } > "$report.host"
            perf stat -x, -e cycles:u,instructions:u -o "$report.csv" -- "$@" > "$report.stdout" 2> "$report.stderr"
            status=$?
            { ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15; cat /proc/loadavg; } >> "$report.host"
            exit "$status"
        ' _ "$name" "$cache" "$binary" --no-tape -static -o "$name.elf" "$campaign/complete-link.c" > "$name.lock" 2>&1
        sha256sum "$name.elf" >> "$report/outputs.sha256"
    done
    for field in stdout stderr elf; do
        cmp "$report/$round-base.$field" "$report/$round-head.$field"
    done
done
for side in base head; do
    name="$report/1-$side"
    "$lock" timeout -k 5 20 taskset -c 2 bash -c '"$1" > "$2.program.stdout" 2> "$2.program.stderr"' _ "$name.elf" "$name" > "$name.program.lock" 2>&1
    readelf -W -S -l -r "$name.elf" > "$name.sections.txt"
done
printf '%s\n' 43 complete > "$report/expected.stdout"
cmp "$report/expected.stdout" "$report/1-base.program.stdout"
cmp "$report/expected.stdout" "$report/1-head.program.stdout"
cmp "$report/1-base.program.stderr" "$report/1-head.program.stderr"
cmp "$report/1-base.sections.txt" "$report/1-head.sections.txt"
printf '%s\n' 'Five paired cold links matched executable bytes and diagnostics. Both programs produced the expected result.'
