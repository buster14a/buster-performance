#!/bin/bash
set -euo pipefail
export BUSTER_CLANG_RESOURCE_DIR="${CLANG%/bin/clang}/lib/clang/23"
printf 'source\tlanes\tround\tbuild\telapsed_ns\tcycles\tinstructions\n' > results/more-compiles.tsv
for case in assembler registry sqlite; do
    lanes=8
    cpus=0-7
    flags=()
    if [[ $case == assembler ]]; then
        lanes=1
        cpus=2
        source=frozen/src/buster/compiler/main_unit_assembler.c
        flags=(-std=gnu23 -Ifrozen/src)
    elif [[ $case == registry ]]; then
        source=inputs/register48000.c
    else
        source="$SQLITE_DIR/sqlite3.c"
        flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$SQLITE_DIR")
    fi
    for round in 0 1 2 3 4 5 6 7; do
        builds=(base head)
        if (( round % 2 )); then builds=(head base); fi
        for build in "${builds[@]}"; do
            ./lock.sh taskset -c "$cpus" timeout 120 perf stat -x , -o results/more.perf -e cycles:u,instructions:u -- results/clock-run results/more.ns "./compiler-$build" --tier1 --lanes "$lanes" -O2 -march=znver5 "${flags[@]}" -c "$source" -o "results/more-$case-$build.o"
            printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$case" "$lanes" "$round" "$build" "$(cat results/more.ns)" "$(awk -F, '$3=="cycles:u" {print $1}' results/more.perf)" "$(awk -F, '$3=="instructions:u" {print $1}' results/more.perf)" >> results/more-compiles.tsv
        done
    done
done
cmp results/more-registry-base.o results/more-registry-head.o
