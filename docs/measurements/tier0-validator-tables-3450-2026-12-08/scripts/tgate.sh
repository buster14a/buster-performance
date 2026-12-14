#!/bin/bash
# tgate.sh OUT ROUNDS A B: the gate's timing lines (gate_patch.py's) of -c --lanes 1 of sqlite3.c, Lua's units and
# musl's units by compiler-A and compiler-B, by two routes (--tier1 and --no-tape), ROUNDS times, the order turning
# each round, pinned to CPU 2, each compile under the lock: OUT/ROUTE-INPUT-NAME-ROUND.txt.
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
work=/dev/shm/claude-epic-3450-gate
rm -rf "$work"; mkdir -p "$work"
: > "$out/status.txt"
for round in $(seq 1 "$rounds"); do
    if (( round % 2 )); then names=("$a" "$b"); else names=("$b" "$a"); fi
    for name in "${names[@]}"; do
        c=$D/compiler-$name
        for route in tier1 no-tape; do
            case $route in no-tape) opt=(--no-tape) ;; tier1) opt=(--tier1) ;; esac
            for input in sqlite lua musl; do
                o=$work/o; rm -rf "$o"; mkdir -p "$o"
                export BUSTER_GATE=$out/$route-$input-$name-$round.txt
                rm -f "$BUSTER_GATE"
                case $input in
                    sqlite) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt") ;;
                    lua) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "$lua"/*.c > /dev/null 2>> "$out/stderr.txt") ;;
                    musl) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2>> "$out/stderr.txt") ;;
                esac
                echo "$round $name $route $input: $? $(wc -l < "$BUSTER_GATE") functions" >> "$out/status.txt"
            done
        done
    done
done
rm -rf "$work"
echo done >> "$out/status.txt"
