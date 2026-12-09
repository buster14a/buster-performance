#!/bin/bash
# same.sh OLD NEW OUT TREE: every unit's plain -c object, exit status and tape bails from OLD and NEW, compared (#4585's
# G2 fix must change nothing they produce): sqlite3.c, musl's src/, TREE's tests/ and the bootstrap's own units.
set -u
old=$1; new=$2; out=$3; tree=$4
L=/home/user/buster/build/selfhost-4252
export BUSTER_CORPUS=/home/user/buster/build/corpus
rm -rf "${out:?}"; mkdir -p "$out"
job()
{
    # job SET INDEX SOURCE ARGS...: one unit by both compilers.
    local set=$1 i=$2 src=$3; shift 3
    local d="$OUT/$set/$i"; mkdir -p "$d"
    (cd "$TREE" && BUSTER_TEST_TAPE_BAILS="$d/old.bails" timeout 120 "$OLD" "$@" -c -o "$d/old.o" "$src" > "$d/old.log" 2>&1); local eo=$?
    (cd "$TREE" && BUSTER_TEST_TAPE_BAILS="$d/new.bails" timeout 120 "$NEW" "$@" -c -o "$d/new.o" "$src" > "$d/new.log" 2>&1); local en=$?
    local verdict=same
    [ $eo = $en ] || verdict=DIFFER
    if [ -e "$d/old.o" ] || [ -e "$d/new.o" ]; then
        cmp -s "$d/old.o" "$d/new.o" || verdict=DIFFER
    fi
    cmp -s <(cat "$d/old.bails" 2>/dev/null) <(cat "$d/new.bails" 2>/dev/null) || verdict=DIFFER
    cmp -s "$d/old.log" "$d/new.log" || verdict=DIFFER
    printf '%s\t%s\t%s\texit %s %s\ttape %s\n' "$verdict" "$set" "$src" "$eo" "$en" "$(readelf -p .comment "$d/new.o" 2>/dev/null | grep -c 'buster tape')"
    [ $verdict = same ] && rm -rf "$d"
}
export -f job; export OLD="$old" NEW="$new" OUT="$out" TREE="$tree"
corpus=(--predefines "$BUSTER_CORPUS/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$BUSTER_CORPUS/headers/usr/lib/clang/23/include" -isystem "$BUSTER_CORPUS/headers/usr/local/include" -isystem "$BUSTER_CORPUS/headers/usr/include")
sqlite=$BUSTER_CORPUS/sqlite
job sqlite 0 "$sqlite/sqlite3.c" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" > "$out/sqlite.tsv"
musl=$BUSTER_CORPUS/libc/musl
mo=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$BUSTER_CORPUS/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$BUSTER_CORPUS/musl-generated/obj/include" -I "$musl/include")
find "$musl/src" -name '*.c' | sort | awk '{print NR" "$0}' | xargs -P 4 -L 1 bash -c 'job musl "$0" "$1" '"$(printf '%q ' "${mo[@]}")" > "$out/musl.tsv"
(cd "$tree" && find tests -name '*.c' | sort) | awk '{print NR" "$0}' | xargs -P 4 -L 1 bash -c 'job tests "$0" "$1" '"$(printf '%q ' "${corpus[@]}")" > "$out/tests.tsv"
mapfile -d '' -t flags < <(tr '\0' '\n' < $L/flags.argv | grep -v -x -e -O3 -e -Wall -e -Werror | tr '\n' '\0')
mapfile -d "" -t sources < $L/sources.argv
i=0
for s in "${sources[@]}"; do i=$((i+1)); job selfhost $i "$s" --lanes 1 "${flags[@]}"; done > "$out/selfhost.tsv"
for t in sqlite musl tests selfhost; do echo "$t: $(grep -c '^same' "$out/$t.tsv") same, $(grep -c '^DIFFER' "$out/$t.tsv") differ, $(awk -F'\t' '$5=="tape 1"' "$out/$t.tsv" | wc -l) by tape"; done
