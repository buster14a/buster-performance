#!/bin/bash
# sqtest.sh CONFIG [GEN] [WINDOW]: sqlite3.c preprocessed by clang with CONFIG's options (bench: the 9700X job's with
# the corpus's headers; shell: the repo's test-sqlite options with the system's), compiled by the generator and linked
# with a clang-built shell.c; the repo's tests/sqlite scripts run by it and by an all-clang shell, each in an empty
# directory, their output and status compared byte for byte.
cd "$(dirname "$0")"
config=${1:-bench}
gen=${2:-./gen-debug}
window=${3:-0}
C=/home/user/corpus
W=$PWD/sq-$config
mkdir -p $W
if [ "$config" = bench ]; then
  defs="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE"
  pp="-undef -nostdinc -std=gnu17 -include $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include"
else
  defs="-DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS"
  pp="-std=gnu17"
fi
set -e
if [ ! -f $W/ref ]; then
  clang -O0 -w $defs -I$C/sqlite -c $C/sqlite/shell.c -o $W/shell.o
  clang -O0 -w $defs -I$C/sqlite -c $C/sqlite/sqlite3.c -o $W/sqlite3-clang.o
  clang $W/shell.o $W/sqlite3-clang.o -lm -o $W/ref
fi
clang -E -P -w $pp $defs -I$C/sqlite $C/sqlite/sqlite3.c -o $W/sqlite3.i 2>/dev/null
$gen $W/sqlite3.i -o $W/sqlite3-tape.o --window $window
clang $W/shell.o $W/sqlite3-tape.o -lm -o $W/tape
set +e
fail=0
for script in /home/user/wt-gen/tests/sqlite/*.sql; do
  name=$(basename $script .sql)
  for shell in ref tape; do
    rm -rf $W/run-$shell; mkdir -p $W/run-$shell
    (cd $W/run-$shell && timeout 120 $W/$shell :memory: ".read $script" > ../$name-$shell.out 2>&1; echo "status $?" >> ../$name-$shell.out)
  done
  if cmp -s $W/$name-ref.out $W/$name-tape.out; then echo "$name: same ($(wc -l < $W/$name-ref.out) lines)"; else echo "$name: DIFFERENT"; fail=1; fi
done
exit $fail
