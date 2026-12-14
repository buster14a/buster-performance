#!/bin/bash
# bgate2.sh OUT ROUNDS A B (bgate.sh with a fresh copy of each compiler every round, as tgate2.sh's): tier0_validate's time per typed entry (benchmark-backend-source and benchmark-backend,
# --only validate: 21-pass medians) by compiler-A and compiler-B, ROUNDS times, the order turning each round, pinned
# to CPU 2, each run under the lock, on musl's units, sqlite3.c, Lua's units and the generated programs.
set -uo pipefail
cd ~/buster-fast-bench/3450-claude-epic || exit 1
D=$PWD
out=$D/$1; rounds=$2; a=$3; b=$4
mkdir -p "$out"
export EXCLUSIVE_OWNER=claude-epic-3450 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3450
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=$D/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    base=${f##*/}
    if [[ -z ${seen[$base]:-} ]]; then seen[$base]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
: > "$out/status.txt"
for round in $(seq 1 "$rounds"); do
    if (( round % 2 )); then names=("$a" "$b"); else names=("$b" "$a"); fi
    mkdir -p "$D/copies"
    for name in "${names[@]}"; do
        cp --reflink=never "$D/compiler-$name" "$D/copies/$name-$round" && sync "$D/copies/$name-$round"
    done
    for name in "${names[@]}"; do
        for warm in 1 2; do
            (cd /dev/shm && : > claude-epic-3450-empty.c && ~/buster-fast-bench/exclusive.sh timeout -k 5 60 taskset -c 2 "$D/copies/$name-$round" -fsyntax-only claude-epic-3450-empty.c > /dev/null 2>&1)
        done
    done
    for name in "${names[@]}"; do
        c=$D/copies/$name-$round
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" benchmark-backend-source --only validate "${M[@]}" "${files[@]}" 2>&1 | grep -v "^backend-source: file=" > "$out/musl-$name-$round.txt"
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" benchmark-backend-source --only validate "${S[@]}" 2>&1 | grep -v "^backend-source: file=" > "$out/sqlite-$name-$round.txt"
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" benchmark-backend-source --only validate "$lua"/*.c 2>&1 | grep -v "^backend-source: file=" > "$out/lua-$name-$round.txt"
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" benchmark-backend --only validate > "$out/generated-$name-$round.txt" 2>&1
        echo "$round $name" >> "$out/status.txt"
    done
    for name in "${names[@]}"; do rm -f "$D/copies/$name-$round"; done
done
rm -f /dev/shm/claude-epic-3450-empty.c
echo done >> "$out/status.txt"
