#!/bin/sh
# buster#4218: a tape -c -w of `int a[] = { [i] = 1, ... }` with N designators in ascending, descending and shuffled
# order, by main's compiler (base) and the change's (fix), each pinned to CPU 2, 50 runs under perf stat. Before each
# measurement the object's .data is kept, the tape bails BUSTER_TEST_TAPE_BAILS records (none expected), and whether
# its .comment says the path wrote it.
# Run it under ~/buster-fast-bench/exclusive.sh.
set -eu
dir=$HOME/buster-fast-bench/4218-claude
cd "$dir"
out=results/$(date -u +%Y%m%dT%H%M%SZ)
mkdir -p "$out"
{ date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; } > "$out/before.txt"
for tree in base fix; do
    git -C "$tree" rev-parse HEAD > "$out/$tree.commit"
    git -C "$tree" diff --stat >> "$out/$tree.commit"
    for n in 1024 2048 4096 16384; do
        for kind in asc desc rand; do
            name=$tree-$kind$n
            rm -f "$out/bails"
            BUSTER_TEST_TAPE_BAILS="$dir/$out/bails" "$tree/build/compiler" -c -w "cases/$kind$n.c" -o "$out/$name.o"
            bails=0
            if [ -f "$out/bails" ]; then bails=$(wc -l < "$out/bails"); fi
            objcopy -O binary -j .data "$out/$name.o" "$out/$name.bin"
            by=$(readelf -p .comment "$out/$name.o" | grep -c 'buster tape' || true)
            taskset -c 2 perf stat -r 50 -x, -e task-clock,cycles,instructions -o "$out/$name.perf" \
                "$tree/build/compiler" -c -w "cases/$kind$n.c" -o /dev/null
            echo "$tree $kind $n bails=$bails tape=$by $(grep -v '^#' "$out/$name.perf" | grep . | cut -d, -f1,3,4 | paste -sd' ')"
        done
    done
done | tee "$out/summary.txt"
for n in 1024 2048 4096 16384; do
    for f in "$out"/*-*"$n".bin; do
        cmp -s "$f" "$out/base-asc$n.bin" || echo "differs: $f" | tee -a "$out/summary.txt"
    done
done
{ date -u +%FT%TZ; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head; } > "$out/after.txt"
echo "$out"
