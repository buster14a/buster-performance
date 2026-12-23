#!/bin/bash
# Compares the objects of two builds of buster-wf-opt over the pinned programs, at -O1 to -O3.
# same.sh BASE HEAD
set -u
base=$1; head=$2; in=/home/user/w/inputs; o=/home/user/w/same; corpus=$in/corpus; lua=$(dirname "$(find $in/lua -name lvm.c | head -1)")
res=$(clang -print-resource-dir)
rad=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$res/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
total=0; differ=0; failed=0
one() # NAME args...
{
    local name=$1; shift; local st=0
    for l in 1 2 3; do
        faketime= "$base" -O$l "$@" -o $o/a.o 2>$o/a.log; local ra=$?
        "$head" -O$l "$@" -o $o/b.o 2>$o/b.log; local rb=$?
        total=$((total+1))
        if [ $ra != 0 ] || [ $rb != 0 ]; then failed=$((failed+1)); echo "$name -O$l: exit $ra $rb: $(tail -1 $o/b.log | cut -c1-160)"
        elif ! cmp -s $o/a.o $o/b.o; then differ=$((differ+1)); echo "$name -O$l: differ ($(stat -c %s $o/a.o) and $(stat -c %s $o/b.o) bytes)"; fi
    done
}
one sqlite3.c -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/sqlite3.c
one shell.c -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/shell.c
for f in $lua/*.c; do one "lua/$(basename $f)" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f; done
echo "after Lua: $total compiles, $differ differ, $failed failed"
for f in $(find $in/c-testsuite -name '0*.c' | sort); do one "ctest/$(basename $f)" -w -c $f; done
echo "after c-testsuite: $total compiles, $differ differ, $failed failed"
cd $in/raddebugger/build && for u in raddbg/raddbg_main radbin/radbin_main linker/lnk; do one "$u" "${rad[@]}" ../src/$u.c; done
echo "after RAD: $total compiles, $differ differ, $failed failed"
