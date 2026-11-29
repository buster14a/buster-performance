#!/bin/bash
# par.sh TAG TURNS NAME...: the readings of the harnesses bin/direct-NAME, each run a waiter of its own on the 9700X's
# lock, all at once, so that each is one short hold and none waits for the one before it. results/TAG-*:
#   stage-NAME-TURN.out     the stages' counters, 31 compiles of sqlite3.c in a process on CPU 2 (user mode)
#   small-SET-NAME-TURN.txt musl's 1,355 units, Lua's 35 units ten times over, or a one-function unit 1,000 times,
#                           a process a unit, the loop under perf stat
# PAR_SETS (default "stage musl lua tiny") chooses the runs.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
S=$C/sqlite/sqlite3.c
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $S)
export FEATURES=$W/features.txt
R=$W/results
mkdir -p $R
tag=$1; turns=$2; shift 2
sets=${PAR_SETS:-stage musl lua tiny}
musl=$C/libc/musl
ls "$musl"/src/*/*.c "$musl"/src/*/x86_64/*.c > $R/$tag-small-musl.list
for round in 1 2 3 4 5 6 7 8 9 10; do ls "$W"/lua/src/*.c; done > $R/$tag-small-lua.list
printf 'int add(int a, int b)\n{\n    return a + b;\n}\n' > $R/$tag-tiny.c
cat > $R/$tag-small-loop.sh <<LOOP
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
    "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt $R/$tag-tiny.c -o "\$3" > /dev/null 2>&1
  done
else
  while read -r unit; do
    "\$1" --predefines $C/provenance/gnu17-pinned-predefines.txt "\${options[@]}" "\$unit" -o "\$3" > /dev/null 2>&1
  done < "$R/$tag-small-\$2.list"
fi
rm -f "\$3"
LOOP
chmod +x $R/$tag-small-loop.sh
stage() # NAME TURN
{
  local o=/dev/shm/3730-to-$tag-$1-$2.o
  ./lock.sh "stage counters, $1" taskset -c 2 bin/direct-$1 "${H[@]}" --repeat 31 --summary --counters -o $o > $R/$tag-stage-$1-$2.out 2>&1
  sha256sum $o >> $R/$tag-stage-$1-$2.out; rm -f $o
}
small() # SET NAME TURN
{
  ./lock.sh "small units ($1), $2" perf stat -x, -e cycles:u,instructions:u,cycles:k,page-faults,task-clock -o $R/$tag-small-$1-$2-$3.txt taskset -c 2 $R/$tag-small-loop.sh $W/bin/direct-$2 $1 /dev/shm/3730-to-$tag-$1-$2-$3.o > $R/$tag-small-$1-$2-$3.log 2>&1
}
for name in "$@"; do [ -x bin/direct-$name ] || { echo "bin/direct-$name is missing" > $R/$tag-failed.txt; exit 1; }; done
for turn in $(seq 1 "$turns"); do
  for name in "$@"; do
    for set in $sets; do
      if [ "$set" = stage ]; then stage $name $turn & else small $set $name $turn & fi
    done
  done
done
wait
touch $R/$tag.done
