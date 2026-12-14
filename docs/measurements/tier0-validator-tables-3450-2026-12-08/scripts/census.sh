#!/bin/bash
# census.sh OUT COMPILER: -c of sqlite3.c, Lua's units and musl's units by compiler-COMPILER (the census build) on one
# lane, by three routes: the default (the tape path first), --no-tape, and --tier1; the validated functions' lines in
# OUT/ROUTE-CORPUS.txt. Each compile under the lock.
set -uo pipefail
cd ~/buster-fast-bench/3450-claude-epic || exit 1
D=$PWD
out=$D/$1; c=$D/compiler-$2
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
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
work=/dev/shm/claude-epic-3450-census
rm -rf "$work"; mkdir -p "$work"
: > "$out/status.txt"
for route in default no-tape tier1; do
    case $route in default) opt=() ;; no-tape) opt=(--no-tape) ;; tier1) opt=(--tier1) ;; esac
    for input in sqlite lua musl; do
        o=$work/$route-$input; mkdir -p "$o"
        export BUSTER_CENSUS=$out/$route-$input.txt
        rm -f "$BUSTER_CENSUS"
        case $input in
            sqlite) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt") ;;
            lua) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "$lua"/*.c > /dev/null 2>> "$out/stderr.txt") ;;
            musl) (cd "$o" && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2>> "$out/stderr.txt") ;;
        esac
        echo "$route $input: $? $(ls "$o" | wc -l) objects $( [ -f "$BUSTER_CENSUS" ] && wc -l < "$BUSTER_CENSUS" || echo 0) functions" >> "$out/status.txt"
    done
done
rm -rf "$work"
echo done > "$out/done"
