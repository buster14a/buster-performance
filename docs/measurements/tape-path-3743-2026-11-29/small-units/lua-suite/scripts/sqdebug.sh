#!/bin/bash
# sqdebug.sh [COMPILER] (with NAME and EXTRA in the environment: a work directory's name and more -D options, as -DSQLITE_DEBUG, which turns SQLite's assertions on, ALWAYS and NEVER among them: assert inside a conditional's arm): sqlite3.c and shell.c compiled by COMPILER -c --tape with the repository's test-sqlite
# options and linked; the repository's tests/sqlite scripts run by that shell and by an all-clang one, each in an
# empty directory: their output and status must be the same bytes. A line a script.
B=${1:-/home/user/buster/build/compiler}; C=/home/user/corpus; W=/tmp/claude-0/sqprod-${NAME:-debug}; R=/home/user/buster
defs="-DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS ${EXTRA:-}"
mkdir -p $W
if [ ! -x $W/ref ]; then
  clang -O0 -w $defs -I$C/sqlite -c $C/sqlite/shell.c -o $W/shell-clang.o && clang -O0 -w $defs -I$C/sqlite -c $C/sqlite/sqlite3.c -o $W/sqlite3-clang.o && clang $W/shell-clang.o $W/sqlite3-clang.o -lm -o $W/ref || { echo "reference build failed"; exit 1; }
fi
for f in sqlite3 shell; do
  $B -c --tape -w $defs -I$C/sqlite $C/sqlite/$f.c -o $W/$f-tape.o 2> $W/$f.err || { echo "$f.c: compile FAILED"; exit 1; }
  echo "$f.c written by: $(readelf -p .comment $W/$f-tape.o | grep -o 'buster[a-z ]*' | head -1)"
done
clang $W/shell-tape.o $W/sqlite3-tape.o -lm -o $W/tape || { echo "link FAILED"; exit 1; }
fail=0
for script in $R/tests/sqlite/*.sql; do
  name=$(basename $script .sql)
  for shell in ref tape; do
    rm -rf $W/run-$shell; mkdir -p $W/run-$shell
    (cd $W/run-$shell && timeout 120 $W/$shell :memory: ".read $script" > ../$name-$shell.out 2>&1; echo "status $?" >> ../$name-$shell.out)
  done
  if cmp -s $W/$name-ref.out $W/$name-tape.out; then echo "$name: same ($(wc -l < $W/$name-ref.out) lines)"; else echo "$name: DIFFERENT"; fail=1; fi
done
exit $fail
