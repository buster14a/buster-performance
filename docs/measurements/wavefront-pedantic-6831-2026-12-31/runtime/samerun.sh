# objects of the run-time programs of docs/commands/ci.md's `runtime` profile, from two builds of buster-opt
# usage: samerun.sh BASE_DRIVER HEAD_DRIVER INPUTS SPEEDTEST1.C
B=$1; H=$2; I=$3; ST=$4; T=$(mktemp -d); same=0; diff=0
cmpo() # name, arguments...
{
    n=$1; shift
    for w in "" --wf-opt; do
        "$B" -O2 $w -isystem "$BUSTER_CLANG_RESOURCE_DIR/include" "$@" -o $T/b.o 2> $T/b.e; rb=$?; "$H" -O2 $w -isystem "$BUSTER_CLANG_RESOURCE_DIR/include" "$@" -o $T/h.o 2> $T/h.e; rh=$?
        if [ "$rb" != 0 ] || [ "$rh" != 0 ]; then cat "$T/b.e" "$T/h.e" >&2; fi
        hb=$(sha256sum < $T/b.o | cut -c1-16); hh=$(sha256sum < $T/h.o | cut -c1-16)
        if [ $rb = 0 ] && [ $rh = 0 ] && cmp -s $T/b.o $T/h.o; then same=$((same+1)); r=same; else diff=$((diff+1)); r=DIFFERENT; fi
        echo "$r $n -O2 $w: $hb $hh exits $rb $rh, $(stat -c %s $T/h.o) bytes"; rm -f $T/?.o
    done
}
echo "base $(sha256sum < $B | cut -c1-16) head $(sha256sum < $H | cut -c1-16)"
SQ="-c -w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$I/corpus/sqlite"
cmpo speedtest1/speedtest1.c $SQ $ST
cmpo speedtest1/sqlite3.c $SQ $I/corpus/sqlite/sqlite3.c
for f in $I/lua/src/*.c; do cmpo lua/$(basename $f) -c -w -DLUA_USE_POSIX -I$I/lua/src $f; done
R=$I/raddebugger; cmpo radbin/radbin_main.c -c -w -std=gnu11 -I$R/src -I$R/src/third_party -I$R/local -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I/usr/include/freetype2 $R/src/radbin/radbin_main.c
echo "$same same, $diff different"; rm -rf $T
