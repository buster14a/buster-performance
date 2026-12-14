#!/bin/bash
set -euo pipefail
db="$HOME/.cache/buster/ci/sqlite.git"
ref=ccc132c5be20ab5c755c97a08d06b1b592fef330
test "$(git --git-dir="$db" show "$ref:manifest.uuid")" = d6e03d8c777cfa2d35e3b60d8ec3e0187f3e9f99d8e2ee9cac695fd6fcdf1a24
git --git-dir="$db" show "$ref:test/speedtest1.c" > inputs/speedtest1.c
mkdir -p results/speedtest
./lock.sh timeout 90 "$CLANG" -O2 -march=znver5 -I"$SQLITE_DIR" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -c inputs/speedtest1.c -o results/speedtest/driver.o
for build in base head clang; do
    obj="results/sqlite3-znver5--$build.o"
    if [[ $build == clang ]]; then
        obj=results/speedtest/clang.o
        ./lock.sh timeout 150 "$CLANG" -O2 -march=znver5 -I"$SQLITE_DIR" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -c "$SQLITE_DIR/sqlite3.c" -o "$obj"
    fi
    ./lock.sh timeout 60 "$CLANG" results/speedtest/driver.o "$obj" -lm -o "results/speedtest/$build"
done
opts=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
for build in base head clang; do
    directory=$(mktemp -d "$PWD/results/speedtest/verify.XXXXXXXX")
    SQLITE_TMPDIR="$directory" ./lock.sh taskset -c 2 timeout 60 "results/speedtest/$build" "${opts[@]}" --verify "$directory/db" > "results/speedtest/$build.verify"
    grep -i 'verification hash' "results/speedtest/$build.verify" > "results/speedtest/$build.hash"
done
cmp results/speedtest/base.hash results/speedtest/clang.hash
cmp results/speedtest/head.hash results/speedtest/clang.hash
printf 'round\tbuild\telapsed_ns\tcycles\tinstructions\n' > results/sqlite-speed.tsv
for round in 0 1 2 3 4 5 6 7; do
    builds=(base head)
    if ((round % 2)); then builds=(head base); fi
    for build in "${builds[@]}"; do
        directory=$(mktemp -d "$PWD/results/speedtest/run.XXXXXXXX")
        SQLITE_TMPDIR="$directory" ./lock.sh taskset -c 2 timeout 90 perf stat -x , -o results/speedtest/perf -e cycles:u,instructions:u -- results/clock-run results/speedtest/ns "results/speedtest/$build" "${opts[@]}" "$directory/db" > "$directory/output"
        printf '%s\t%s\t%s\t%s\t%s\n' "$round" "$build" "$(cat results/speedtest/ns)" "$(awk -F, '$3=="cycles:u" {print $1}' results/speedtest/perf)" "$(awk -F, '$3=="instructions:u" {print $1}' results/speedtest/perf)" >> results/sqlite-speed.tsv
    done
done
cat results/speedtest/head.hash
