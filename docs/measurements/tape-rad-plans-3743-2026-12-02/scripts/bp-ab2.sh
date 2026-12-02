#!/usr/bin/env bash
# Builds compared on RAD's five units and sqlite3.c by --tape: whole processes on CPU 2, one perf stat a run, the
# builds in turn within each round. Usage: bp-ab.sh OUTDIR ROUNDS NAME=COMPILER...   (under exclusive.sh)
# Writes OUTDIR/runs.tsv: round, unit, build, then perf stat's counts; and checks that every build wrote the same
# objects (objects.txt).
set -uo pipefail
out=$(realpath -m -- "$1"); rounds=$2; shift 2
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p "$out"
names=(); compilers=()
for pair in "$@"; do names+=("${pair%%=*}"); compilers+=("$(realpath -- "${pair#*=}")"); done
source "$kit/options.sh"
cd "$kit/raddebugger/build"
units=("${rad_units[@]}" zydis_only sqlite3)
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; grep -E 'AnonHugePages|MemFree|^Cached' /proc/meminfo; } > "$out/host-before.txt"
events=cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock
: > "$out/runs.tsv"
: > "$out/objects.txt"
args_of() {
    if [[ $1 == sqlite3 ]]; then
        unit_args=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
    else
        unit_args=("${rad_flags[@]}" "../src/$1.c")
    fi
}
# The objects first: each unit by every build, one after the other (radlink has __TIME__).
for unit in "${units[@]}"; do
    name=$(basename "$unit"); args_of "$unit"
    for b in "${!names[@]}"; do
        "${compilers[$b]}" "${unit_args[@]}" -o "/dev/shm/3743-claude-rad-ab-${names[$b]}-$name.o" > "$out/${names[$b]}-$name.log" 2>&1 || echo "FAILED ${names[$b]} $name" >> "$out/objects.txt"
    done
    for b in "${!names[@]}"; do
        printf '%s\t%s\t%s\t%s\n' "$name" "${names[$b]}" "$(sha256sum < "/dev/shm/3743-claude-rad-ab-${names[$b]}-$name.o" | cut -c1-16)" "$(LC_ALL=C readelf -p .comment "/dev/shm/3743-claude-rad-ab-${names[$b]}-$name.o" 2>/dev/null | grep -o 'buster.*' | head -1)" >> "$out/objects.txt"
    done
    rm -f /dev/shm/3743-claude-rad-ab-*-"$name".o
done
for round in $(seq 1 "$rounds"); do
    for unit in "${units[@]}"; do
        name=$(basename "$unit"); args_of "$unit"
        # One compile that is not counted: the unit's files and the tables' pages are warm for every build alike.
        taskset -c 2 "${compilers[0]}" "${unit_args[@]}" -o /dev/shm/3743-claude-rad-ab.o > /dev/null 2>&1
        # The builds in an order that turns with the round, so that none is always the first after another unit.
        for k in "${!names[@]}"; do
            b=$(( (k + round) % ${#names[@]} ))
            taskset -c 2 perf stat -x, -e "$events" -o /dev/shm/3743-claude-rad-ab.stat "${compilers[$b]}" "${unit_args[@]}" -o /dev/shm/3743-claude-rad-ab.o > /dev/null 2>&1
            printf '%s\t%s\t%s\t%s\n' "$round" "$name" "${names[$b]}" "$(grep -v '^#' /dev/shm/3743-claude-rad-ab.stat | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')" >> "$out/runs.tsv"
        done
    done
done
rm -f /dev/shm/3743-claude-rad-ab.stat /dev/shm/3743-claude-rad-ab.o
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; } > "$out/host-after.txt"
echo "done: $(wc -l < "$out/runs.tsv") runs"
