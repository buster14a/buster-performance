#!/usr/bin/env bash
# objs.sh A B: every unit compiled by A's compiler and by B's: the same exit status, the same output and the same
# object bytes. Each set holds the lock on its own.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
export A=$W/$1/build/compiler B=$W/$2/build/compiler W
export CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
export LUA=$W/lua-5.4.8 kit=$W/raddebugger-tape-5b0d5f6
cat > objs-lib.sh <<'LIB'
source $kit/options.sh
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
H=(--predefines $CORP/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $CORP/headers/usr/lib/clang/23/include -isystem $CORP/headers/usr/local/include -isystem $CORP/headers/usr/include)
same=0; differ=0; tape=0
check() { # name, then the compiler's arguments
  local name=$1; shift
  "$A" "$@" -o /dev/shm/tcky-oa.o > /dev/shm/tcky-oa.txt 2>&1; local sa=$?
  "$B" "$@" -o /dev/shm/tcky-ob.o > /dev/shm/tcky-ob.txt 2>&1; local sb=$?
  if [ $sa = $sb ] && cmp -s /dev/shm/tcky-oa.txt /dev/shm/tcky-ob.txt && { [ $sa != 0 ] || cmp -s /dev/shm/tcky-oa.o /dev/shm/tcky-ob.o; }; then
    same=$((same + 1))
    if [ $sa = 0 ] && readelf -p .comment /dev/shm/tcky-oa.o 2> /dev/null | grep -q 'buster tape'; then tape=$((tape + 1)); fi
  else
    differ=$((differ + 1)); echo "DIFFERS $name: exit $sa and $sb"
  fi
  rm -f /dev/shm/tcky-oa.o /dev/shm/tcky-ob.o /dev/shm/tcky-oa.txt /dev/shm/tcky-ob.txt
}
report() { echo "$1: $same the same ($tape the tape path's), $differ differ"; }
LIB
run_set() { ~/buster-fast-bench/exclusive.sh bash -c "source $W/objs-lib.sh; $1; report $2"; }
{
run_set 'cd $LUA/src; for f in *.c; do check lua/$f --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f; check lua-g/$f --tape -c -g -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f; done' lua
run_set 'cd $CORP; for f in libc/musl/src/*/*.c; do check $f "${musl[@]}" $f; done' musl
run_set 'cd $CORP; for f in $(ls libc/musl/src/*/*.c | awk "NR % 4 == 0"); do check g/$f "${musl[@]}" -g $f; done' musl-g
run_set 'cd $kit/raddebugger/build; for u in "${rad_units[@]}"; do check rad/$u "${rad_flags[@]}" ../src/$u.c; check rad-g/$u "${rad_flags[@]}" -g ../src/$u.c; done' rad
run_set 'cd $CORP/sqlite; for g in "" -g; do check sqlite3$g --tape -c $g -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c; check shell$g --tape -c $g -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I. shell.c; done' sqlite
cd $W/main2; find tests -name '*.c' | sort > $W/objs-tests.txt; cd $W
split -n l/4 -d objs-tests.txt objs-tests-part.
for p in objs-tests-part.*; do
  run_set "cd $W/main2; while read f; do check \$f --tape -c \"\${H[@]}\" \$f; done < $W/$p" tests-$p
done
rm -f objs-tests-part.*
echo done
} > objs.log 2>&1
