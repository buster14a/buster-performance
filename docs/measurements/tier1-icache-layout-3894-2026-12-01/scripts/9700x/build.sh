#!/usr/bin/env bash
# build.sh VARIANTS: one hold: each line of VARIANTS ("NAME COMPILER SOURCES DEFINES...": COMPILER base or head, i.e.
# compiler-COMPILER, SOURCES the inputs directory with sqlite/ and st/) compiled to obj/NAME.o (speedtest1, the campaign's
# flags), linked after each SHIFTS padding object to exe/st-NAME-sN, each checked by --verify; nm of each object's
# landmarks to obj/NAME.nm. Prints a line per variant and per failure.
set -u
. $(dirname $0)/common.sh
SHIFTS=${SHIFTS:-$(seq -s " " 0 528 16368)}
HASH="1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739"
cd $W || exit 1
mkdir -p obj exe check
status=0
while read -r name comp src defs; do
    [ -z "$name" ] && continue
    [ "$defs" = "-" ] && defs=""
    # COMPILER "obj": obj/NAME.o was built elsewhere (the cloud's experiment compiler) and shipped.
    if [ $comp != obj ]; then
        taskset -c 2 $W/compiler-$comp $STFLAGS $defs -I$W/$src/sqlite -I$W/$src/st -c $W/$src/st/speedtest1-unity.c -o obj/$name.o 2> obj/$name.err || { echo "$name compile failed"; status=1; continue; }
    fi
    nm -n obj/$name.o | grep -E " (sqlite3VdbeExec|pad3894_before|pad3894_after|blobSeekToRow|yy_reduce|sqlite3Insert|sqlite3BtreeIndexMoveto)$" | tr '\n' ' ' > obj/$name.nm
    echo "$name $(sha256sum < obj/$name.o | cut -c1-16) $(cat obj/$name.nm)"
    for n in $SHIFTS; do
        cc -o exe/st-$name-s$n pad/pad$n.o obj/$name.o -lm || { echo "link $name $n failed"; status=1; continue; }
        d=$(mktemp -d /dev/shm/st3894.XXXXXX) && mkdir $d/db $d/tmp
        (cd $d/db && SQLITE_TMPDIR=$d/tmp $W/exe/st-$name-s$n $STOPTS --verify speedtest1.db > $W/check/st.txt 2>&1); rc=$?
        rm -rf $d
        grep -qx "Verification Hash: $HASH" check/st.txt || { echo "check $name $n failed rc=$rc $(grep 'Verification Hash' check/st.txt)"; status=1; }
    done
done < $1
exit $status
