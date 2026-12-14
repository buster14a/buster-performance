#!/bin/bash
# corpus.sh COMPILER OUTDIR [extra options...]: -c --tier1 of sqlite3.c, Lua's units and musl's units, one lane.
set -uo pipefail
compiler=$(realpath "$1"); out=$2; shift 2
corpus=/home/user/corpus/ci
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=/home/user/corpus/lua/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
rm -rf "$out"; mkdir -p "$out/sqlite" "$out/lua" "$out/musl"
(cd "$out/sqlite" && "$compiler" -c "$@" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2> ../stderr-sqlite.txt); echo "sqlite: $?"
(cd "$out/lua" && "$compiler" -c "$@" --lanes 1 "$lua"/*.c > /dev/null 2> ../stderr-lua.txt); echo "lua: $?"
(cd "$out/musl" && "$compiler" -c "$@" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2> ../stderr-musl.txt); echo "musl: $?"
find "$out" -name '*.o' | wc -l
