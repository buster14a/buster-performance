#!/bin/bash
# check.sh COMPILER MODE...: sqlite3.c and RAD's five units by COMPILER with BUSTER_STUDY unset and with each MODE;
# says whether each mode's object is the unset one's bytes. (lnk.c has __TIME__ in a string, and the tape path
# isn't taken with SOURCE_DATE_EPOCH set: the unset compile is made again right before each mode's, and a
# difference is tried three times.)
set -u
C=$1; shift
IN=/tmp/claude-0/s/875126406573/scratchpad/in
O=/tmp/claude-0/s/875126406573/scratchpad/work/o; mkdir -p $O
sq=(--tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c)
KIT=$IN/rad/raddebugger-tape-5b0d5f6
source $KIT/options.sh
run() { # run NAME DIR ARGS...
    local name=$1 dir=$2; shift 2
    ( cd $dir
      for mode in "${modes[@]}"; do
          same=DIFFER
          for try in 1 2 3; do
              rm -f $O/$name.base.o $O/$name.m.o $O/$name.m.bails $O/$name.base.bails
              env -u BUSTER_STUDY BUSTER_TEST_TAPE_BAILS=$O/$name.base.bails $C "$@" -o $O/$name.base.o; bst=$?
              BUSTER_STUDY=$mode BUSTER_TEST_TAPE_BAILS=$O/$name.m.bails $C "$@" -o $O/$name.m.o; st=$?
              if cmp -s $O/$name.base.o $O/$name.m.o; then same=SAME; break; fi
          done
          echo "$name $mode status $bst $st $same by [$(readelf -p .comment $O/$name.base.o 2>/dev/null | grep -o 'buster[a-z -]*' | head -1)] [$(readelf -p .comment $O/$name.m.o 2>/dev/null | grep -o 'buster[a-z -]*' | head -1)] bails [$(cat $O/$name.base.bails 2>/dev/null)] [$(cat $O/$name.m.bails 2>/dev/null)]"
      done )
}
modes=("$@")
run sqlite3 $IN/sqlite "${sq[@]}"
for u in "${rad_units[@]}"; do
    run $(basename $u) $KIT/raddebugger/build "${rad_flags[@]}" ../src/$u.c
done
