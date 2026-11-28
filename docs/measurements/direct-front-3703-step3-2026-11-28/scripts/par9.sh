#!/bin/bash
# par9.sh: par.sh again for the tree the pull request has after its first CI run (head9: head8 with the quotes'
# parity by a deposit and a subtraction, where head8 used a carry-less multiply, which CI's vector target does not
# build, and with the test changes made after head8 was shipped), beside main's own (base7). The 9700X's lock had fifty waiters and builds of minutes in it:
# after the harness's build, each run is a waiter of its own, all at once, so that each is still one short hold and
# none waits for the one before it. A run's files carry its name: results/f12-*.
#   stage-NAME-TURN.out     the stages' counters, 31 compiles of sqlite3.c in a process (as stage.sh)
#   small-SET-NAME.txt      musl's 1,355 units, or Lua's 35 ten times over, a process a unit, under perf stat
#   small-tiny-NAME.txt     a one-function unit with no include, 1,000 processes, under perf stat
#   prof-NAME-cycles.txt    the profile by function (as prof.sh)
#   measure-compile.out     the product as the 9700X job builds it, and its count of the compile
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
R=$W/results
[ -x bin/direct-hf9 ] || ./lock.sh "build hf9" ./mk.sh hf9 tree-head9 > $R/f12-build-hf9.log 2>&1
[ -x bin/direct-base7 ] || ./lock.sh "build base7" ./mk.sh base7 tree-base7 > $R/f12-build-base7.log 2>&1
[ -x bin/direct-hf9 ] && [ -x bin/direct-base7 ] || { echo "a harness is missing" > $R/f12-failed.txt; exit 1; }

# The small units' lists and loops (as small.sh and tiny.sh write them).
musl=$C/libc/musl
ls "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c > $R/f12-small-musl.list
for round in 1 2 3 4 5 6 7 8 9 10; do ls "$W"/lua/src/*.c; done > $R/f12-small-lua.list
printf 'int add(int a, int b)\n{\n    return a + b;\n}\n' > $R/f12-tiny.c
cat > $R/f12-small-loop.sh <<LOOP
#!/bin/bash
# \$1: the harness; \$2: musl, lua or tiny; \$3: the object's name.
export FEATURES=$W/features.txt
if [ "\$2" = musl ]; then
  options=(-D_XOPEN_SOURCE=700 -I$musl/arch/x86_64 -I$musl/arch/generic -I$C/musl-generated/obj/src/internal -I$musl/src/include -I$musl/src/internal -I$C/musl-generated/obj/include -I$musl/include)
elif [ "\$2" = lua ]; then
  options=(-DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I$W/lua/src -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
else
  options=()
fi
if [ "\$2" = tiny ]; then
  for i in \$(seq 1 1000); do
    "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt $R/f12-tiny.c -o "\$3" > /dev/null 2>&1
  done
else
  while read -r unit; do
    "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt "\${options[@]}" "\$unit" -o "\$3" > /dev/null 2>&1
  done < "$R/f12-small-\$2.list"
fi
rm -f "\$3"
LOOP
chmod +x $R/f12-small-loop.sh

stage() # NAME TURN
{
  local o=/dev/shm/3703-front-f12-$1-$2.o
  ./lock.sh "stage counters, $1" taskset -c 2 bin/direct-$1 "${H[@]}" --repeat 31 --summary --counters -o $o > $R/f12-stage-$1-$2.out 2>&1
  sha256sum $o >> $R/f12-stage-$1-$2.out; rm -f $o
}
small() # SET NAME
{
  ./lock.sh "small units ($1), $2" perf stat -x, -e cycles:u,instructions:u,cycles:k,page-faults,task-clock -o $R/f12-small-$1-$2.txt taskset -c 2 $R/f12-small-loop.sh $W/bin/direct-$2 $1 /dev/shm/3703-front-f12-$1-$2.o > $R/f12-small-$1-$2.log 2>&1
}
profile() # NAME
{
  local d=/dev/shm/3703-front-f12-$1.perf o=/dev/shm/3703-front-f12-prof-$1.o
  ./lock.sh "profile, $1" perf record -q -e cycles:u -c 20011 -o $d taskset -c 2 bin/direct-$1 "${H[@]}" --repeat 31 --summary -o $o > $R/f12-prof-$1-cycles.log 2>&1
  perf report -i $d --stdio --no-children --percent-limit 0.4 2>/dev/null | grep -v "^#" | grep -v "^$" > $R/f12-prof-$1-cycles.txt
  rm -f $d $o
}
product()
{
  local sqlite=$C/sqlite
  cd tree-head9
  "$W/lock.sh" "stage the toolchain" bash tools/ci/session-toolchain.sh stage > $R/f12-toolchain.log 2>&1
  BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 "$W/lock.sh" "build the product (the job's count of the compile)" ./build.sh --config Release > $R/f12-build.log 2>&1
  "$W/lock.sh" "the job's count of the compile" taskset -c 2 ./build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" > $R/f12-measure-compile.out 2>&1
  cd "$W"
}
for turn in 1 2; do for name in hf9 base7; do stage $name $turn & done; done
for set in musl lua tiny; do for name in base7 hf9; do small $set $name & done; done
product &
wait
touch $R/f8.done
