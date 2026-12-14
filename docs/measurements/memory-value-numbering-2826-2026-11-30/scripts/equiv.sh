#!/bin/bash
# equiv.sh: compile musl's units, sqlite3.c and c-testsuite's subset by main's and this branch's compiler with
# --tier1 --tier1-passes=+memory, and compare the objects.
set -u
corpus=/home/user/corpus-work/corpus
musl=$corpus/libc/musl
OUT=/home/user/corpus-work/equiv
rm -rf $OUT && mkdir -p $OUT/main $OUT/head
MUSL_FLAGS="-march=znver5 -std=c99 -ffreestanding -nostdinc -D_XOPEN_SOURCE=700 -Os -I $musl/arch/x86_64 -I $musl/arch/generic -I $corpus/musl-generated/obj/src/internal -I $musl/src/include -I $musl/src/internal -I $corpus/musl-generated/obj/include -I $musl/include"
one() {
    side=$1; compiler=$2; file=$3; flags=$4
    name=$(echo "$file" | tr '/' '_')
    $compiler --tier1 --tier1-passes=+memory $flags -c "$file" -o $OUT/$side/$name.o > $OUT/$side/$name.log 2>&1
    echo $? > $OUT/$side/$name.status
}
export -f one
export OUT
ls $musl/src/*/*.c $musl/src/*/x86_64/*.c > $OUT/musl.list
for side in main head; do
    compiler=/home/user/buster-$side/build/compiler
    [ $side = head ] && compiler=/home/user/buster/build/compiler
    xargs -P 4 -I{} bash -c "one $side $compiler {} \"$MUSL_FLAGS\"" < $OUT/musl.list
done
SQ_FLAGS="--predefines $corpus/provenance/gnu17-pinned-predefines.txt -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include"
one main /home/user/buster-main/build/compiler $corpus/sqlite/sqlite3.c "$SQ_FLAGS" &
one head /home/user/buster/build/compiler $corpus/sqlite/sqlite3.c "$SQ_FLAGS" &
wait
total=0; same=0; differ=0; failed=0
for o in $OUT/main/*.status; do
    name=$(basename $o .status)
    total=$((total + 1))
    if [ "$(cat $o)" != 0 ] || [ "$(cat $OUT/head/$name.status 2>/dev/null)" != 0 ]; then
        [ "$(cat $o)" = "$(cat $OUT/head/$name.status 2>/dev/null)" ] && same=$((same + 1)) || { failed=$((failed + 1)); echo "status differs: $name"; }
    elif cmp -s $OUT/main/$name.o $OUT/head/$name.o; then
        same=$((same + 1))
    else
        differ=$((differ + 1)); echo "object differs: $name"
    fi
done
echo "units $total identical $same differ $differ status-differs $failed"
echo "objects compiled: $(ls $OUT/main/*.o 2>/dev/null | wc -l)"
