#!/usr/bin/env bash
# The fix against its base on the 9700X: sqlite3.c's --tape instructions (the job's own step), the RAD units' paths and
# times, each binary in turn. Usage: bp-fix-measure.sh BASE_COMPILER HEAD_COMPILER OUTDIR   (under exclusive.sh)
set -uo pipefail
base=$(realpath -- "$1")
head=$(realpath -- "$2")
out=$(realpath -m -- "$3")
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p "$out"
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; } > "$out/host-before.txt"
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check > "$out/sqlite-sha.txt" 2>&1
for side in base head; do
    compiler=${!side}
    for mode in "--tape" ""; do
        tag=${mode:+tape}; tag=${tag:-direct}
        taskset -c 2 "$compiler" measure-compile --runs 3 -- $mode -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" -o "/dev/shm/3743-claude-rad-sq-$side-$tag.o" > "$out/sqlite-$side-$tag.txt" 2>&1
    done
done
cmp /dev/shm/3743-claude-rad-sq-base-tape.o /dev/shm/3743-claude-rad-sq-head-tape.o && echo "sqlite3.c --tape objects: identical" > "$out/sqlite-objects.txt" || echo "sqlite3.c --tape objects: DIFFER" > "$out/sqlite-objects.txt"
rm -f /dev/shm/3743-claude-rad-sq-*.o
source "$kit/options.sh"
cd "$kit/raddebugger/build"
: > "$out/rad.tsv"
for side in base head; do
    compiler=${!side}
    for unit in "${rad_units[@]}"; do
        name=$(basename "$unit")
        obj="/dev/shm/3743-claude-rad-$side-$name.o"
        rm -f "$obj" "$out/$side-$name.bails"
        BUSTER_TEST_TAPE_BAILS="$out/$side-$name.bails" taskset -c 2 "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o "$obj" > "$out/$side-$name.log" 2>&1
        status=$?
        producer=$(LC_ALL=C readelf -p .comment "$obj" 2>/dev/null | grep -o 'buster.*' | head -1)
        ms=-
        if [[ $status -eq 0 ]]; then
            taskset -c 2 perf stat -x, -r 15 -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults,task-clock -o "$out/$side-$name.stat" "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o "$obj" > /dev/null 2>&1
            ms=$(awk -F, '$3 == "task-clock" {printf "%.2f", $1}' "$out/$side-$name.stat")
        fi
        printf '%s\t%s\tstatus=%s\tproducer=%s\ttask-clock-ms=%s\tbail=%s\n' "$side" "$name" "$status" "${producer:-none}" "$ms" "$(head -1 "$out/$side-$name.bails" 2>/dev/null | cut -f1)" >> "$out/rad.tsv"
        rm -f "$obj"
    done
done
{ ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; cat /proc/loadavg; } > "$out/host-after.txt"
cat "$out/rad.tsv"
grep -h "instructions\|median\|user" "$out"/sqlite-*-*.txt | head -40
cat "$out/sqlite-objects.txt"
