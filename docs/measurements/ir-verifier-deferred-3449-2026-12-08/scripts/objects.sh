#!/bin/bash
# objects.sh OUT BASE HEAD CENSUS: the objects of -c --tier1 of sqlite3.c, Lua and musl, and of --tier1-passes=+all of
# sqlite3.c, by compiler-BASE and compiler-HEAD (their SHA-256, which must be equal: the verifier writes nothing), and
# the census of the rows' routes by compiler-CENSUS over the same compiles. Run under the lock.
set -uo pipefail
cd ~/buster-fast-bench/3449-claude-epic || exit 1
D=$PWD
out=$D/$1; base=$2; head=$3; census=$4
mkdir -p "$out"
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
work=/dev/shm/claude-epic-3449-objects
rm -rf "$work"; mkdir -p "$work"
: > "$out/status.txt"
for v in $base $head $census; do
    for input in sqlite-tier1 sqlite-all lua-tier1 musl-tier1; do
        o=$work/$v-$input; mkdir -p "$o"
        [ "$input" = sqlite-all ] && opt=(--tier1 --tier1-passes=+all) || opt=(--tier1)
        c=$D/compiler-$v
        export BUSTER_VERIFY_CENSUS=$out/census-$input.bin
        [ "$v" = "$census" ] && rm -f "$BUSTER_VERIFY_CENSUS"
        case $input in
            sqlite-*) (cd "$o" && taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${S[@]}" -o sqlite3.o > /dev/null 2>> "$out/stderr.txt") ;;
            lua-*) (cd "$o" && taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "$lua"/*.c > /dev/null 2>> "$out/stderr.txt") ;;
            musl-*) (cd "$o" && taskset -c 2 "$c" -c "${opt[@]}" --lanes 1 "${M[@]}" "${files[@]}" > /dev/null 2>> "$out/stderr.txt") ;;
        esac
        echo "$v $input: $? $(ls "$o" | wc -l) objects" >> "$out/status.txt"
        (cd "$o" && sha256sum *.o) > "$out/objects-$v-$input.txt"
    done
done
for input in sqlite-tier1 sqlite-all lua-tier1 musl-tier1; do
    if cmp -s "$out/objects-$base-$input.txt" "$out/objects-$head-$input.txt" && cmp -s "$out/objects-$base-$input.txt" "$out/objects-$census-$input.txt"; then r=identical; else r=DIFFERENT; fi
    echo "$input: $(wc -l < "$out/objects-$base-$input.txt") objects, $r" >> "$out/objects.txt"
done
rm -rf "$work"
python3 census_read.py "$out"/census-*.bin > "$out/census.txt" 2>&1
echo done > "$out/done"
