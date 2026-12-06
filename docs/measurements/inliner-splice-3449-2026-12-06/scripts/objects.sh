#!/bin/bash
# objects.sh OUT VARIANT...: every object of -c --tier1 and -c --tier1 --tier1-passes=+all of sqlite3.c, Lua and musl
# (one lane) by compiler-tVARIANT, as sha256 lines in OUT/objects-VARIANT-MODE.txt, and each list's own digest.
set -uo pipefail
cd ~/buster-fast-bench/3449-inline-claude-fable || exit 1
D=$PWD
out=$D/$1; shift
mkdir -p "$out"
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$corpus/sqlite
musl=$corpus/libc/musl
lua=$D/../3449-claude-fable/lua-5.4.8/src
export LC_ALL=C
files=()
declare -A seen
for f in "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c; do
    b=${f##*/}
    if [[ -z ${seen[$b]:-} ]]; then seen[$b]=1; files+=("$f"); fi
done
S=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
M=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$corpus/musl-generated/obj/include" -I "$musl/include")
work=/dev/shm/claude-fable-3449-inline-objects
for v in "$@"; do
    for mode in tier1 all; do
        [ "$mode" = all ] && opt=(--tier1 --tier1-passes=+all) || opt=(--tier1)
        rm -rf "$work"; mkdir -p "$work/sqlite" "$work/lua" "$work/musl"
        (cd "$work/sqlite" && "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2> "$out/stderr-$v-$mode-sqlite.txt"); a=$?
        (cd "$work/lua" && "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "$lua"/*.c > /dev/null 2> "$out/stderr-$v-$mode-lua.txt"); b=$?
        (cd "$work/musl" && "$D/compiler-t$v" -c "${opt[@]}" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2> "$out/stderr-$v-$mode-musl.txt"); c=$?
        (cd "$work" && find . -name '*.o' | sort | xargs sha256sum) > "$out/objects-$v-$mode.txt"
        echo "$v $mode: exit $a $b $c, $(wc -l < "$out/objects-$v-$mode.txt") objects, $(sha256sum < "$out/objects-$v-$mode.txt" | cut -c1-16), stderr $(cat "$out"/stderr-$v-$mode-*.txt | sha256sum | cut -c1-16)" >> "$out/summary.txt"
    done
done
rm -rf "$work"
echo done > "$out/done"
