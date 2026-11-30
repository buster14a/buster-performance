#!/bin/bash
# equiv2.sh COMPILER_A ENV_A COMPILER_B ENV_B OUTDIR: musl's units, sqlite3.c, Lua's units and c-testsuite's subset by two
# compiler/policy pairs with --tier1 --tier1-passes=+memory; compares the objects.
set -u
A=$1; EA=$2; B=$3; EB=$4; OUT=$5
corpus=/home/user/corpus
musl=$corpus/libc/musl
rm -rf $OUT && mkdir -p $OUT/a $OUT/b
MUSL_FLAGS="-march=znver5 -std=c99 -ffreestanding -nostdinc -D_XOPEN_SOURCE=700 -Os -I $musl/arch/x86_64 -I $musl/arch/generic -I $corpus/musl-generated/obj/src/internal -I $musl/src/include -I $musl/src/internal -I $corpus/musl-generated/obj/include -I $musl/include"
SQ_FLAGS="--predefines $corpus/provenance/gnu17-pinned-predefines.txt -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include"
LUA_FLAGS="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
one() {
    side=$1; compiler=$2; env=$3; file=$4; flags=$5
    name=$(echo "$file" | tr '/' '_')
    env BUSTER_MEMORY_POLICY=$env $compiler --tier1 --tier1-passes=+memory $flags -c "$file" -o $OUT/$side/$name.o > $OUT/$side/$name.log 2>&1
    echo $? > $OUT/$side/$name.status
}
export -f one
export OUT
ls $musl/src/*/*.c $musl/src/*/x86_64/*.c | sed "s|\$| $MUSL_FLAGS|" > $OUT/list
echo "$corpus/sqlite/sqlite3.c $SQ_FLAGS" >> $OUT/list
ls /home/user/inputs/lua-5.4.8/src/*.c | sed "s|\$| $LUA_FLAGS|" >> $OUT/list
for t in $(sed -n 's|^\([0-9][0-9]*\)$|\1|p' /home/user/buster/tests/c-testsuite/subset.txt); do f=/home/user/c-testsuite/tests/single-exec/$t.c; [ -f $f ] && echo "$f " >> $OUT/list; done
for side in a b; do
    if [ $side = a ]; then compiler=$A; env=$EA; else compiler=$B; env=$EB; fi
    while read -r file flags; do printf '%s\0%s\0' "$file" "$flags"; done < $OUT/list | xargs -0 -n 2 -P 4 bash -c "one $side $compiler $env \"\$0\" \"\$1\""
done
total=0; same=0; differ=0; failed=0
for o in $OUT/a/*.status; do
    name=$(basename $o .status)
    total=$((total + 1))
    if [ "$(cat $o)" != 0 ] || [ "$(cat $OUT/b/$name.status 2>/dev/null)" != 0 ]; then
        [ "$(cat $o)" = "$(cat $OUT/b/$name.status 2>/dev/null)" ] && same=$((same + 1)) || { failed=$((failed + 1)); echo "status differs: $name"; }
    elif cmp -s $OUT/a/$name.o $OUT/b/$name.o; then
        same=$((same + 1))
    else
        differ=$((differ + 1)); echo "object differs: $name"
    fi
done
echo "units $total identical $same differ $differ status-differs $failed; failing in both: $(grep -L '^0$' $OUT/a/*.status | wc -l)"
