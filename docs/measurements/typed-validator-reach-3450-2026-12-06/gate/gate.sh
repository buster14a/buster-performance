#!/bin/bash
# gate.sh OUT ROUNDS NAME...: tier0_validate's time per typed entry (benchmark-backend-source and benchmark-backend,
# --only validate: 21-pass medians) by each compiler-NAME in turn, ROUNDS times, pinned to CPU 2, on musl's units,
# sqlite3.c, Lua's units and the generated programs. Run it under the 9700X's lock.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
out=$1; rounds=$2; shift 2
corpus=~/buster-fast-bench/2850-claude-3500/corpus
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=~/buster-fast-bench/1213-claude/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
rm -rf "$out"; mkdir -p "$out"
for round in $(seq 1 "$rounds"); do
    for name in "$@"; do
        c=$PWD/compiler-$name
        taskset -c 2 "$c" benchmark-backend-source --only validate "${M[@]}" "${files[@]}" 2>&1 | grep -v "^backend-source: file=" > "$out/musl-$name-$round.txt"
        taskset -c 2 "$c" benchmark-backend-source --only validate "${S[@]}" 2>&1 | grep -v "^backend-source: file=" > "$out/sqlite-$name-$round.txt"
        taskset -c 2 "$c" benchmark-backend-source --only validate "$lua"/*.c 2>&1 | grep -v "^backend-source: file=" > "$out/lua-$name-$round.txt"
        taskset -c 2 "$c" benchmark-backend --only validate > "$out/generated-$name-$round.txt" 2>&1
    done
done
grep -H "^validate \|vector path alone" "$out"/*.txt
