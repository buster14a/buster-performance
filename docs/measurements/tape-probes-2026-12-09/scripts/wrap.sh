#!/usr/bin/env bash
# wrap.sh COMPILER: sqlite3.c compiled as the main file and through a one-line main file that includes it (its
# #define lines are then a header's, which the front reads where a macro is first used): user instructions and
# cycles, mean of 10, CPU 2, in the order direct, wrapped, wrapped, direct; then the same under --no-tape (2 runs).
compiler=$1
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
S=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
F="-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$S"
printf '#include "%s/sqlite3.c"\n' "$S" > "$work/wrap.c"
export BUSTER_EXIT_HELPER=0
for f in "$S/sqlite3.c" "$work/wrap.c"; do
    rm -f "$work/bails.txt"; BUSTER_TEST_TAPE_BAILS=$work/bails.txt taskset -c 2 "$compiler" $F -c "$f" -o "$work/w.o" 2>&1 | head -3; echo "bails ${f##*/}: $(cat "$work/bails.txt" 2>/dev/null | cut -c1-120)"; sha256sum "$work/w.o" | cut -c1-16; size "$work/w.o" | tail -1
done
for f in "$S/sqlite3.c" "$work/wrap.c" "$work/wrap.c" "$S/sqlite3.c"; do
    echo "== ${f##*/}"
    timeout -k 2 40 perf stat -r 10 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" $F -c "$f" -o "$work/w.o" 2>&1 > /dev/null | grep -E "instructions|cycles|elapsed"
done
for f in "$S/sqlite3.c" "$work/wrap.c"; do
    echo "== --no-tape ${f##*/}"
    timeout -k 2 40 perf stat -r 2 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" --no-tape $F -c "$f" -o "$work/w.o" 2>&1 > /dev/null | grep -E "instructions|cycles"
done
rm -f "$work/wrap.c" "$work/w.o"
