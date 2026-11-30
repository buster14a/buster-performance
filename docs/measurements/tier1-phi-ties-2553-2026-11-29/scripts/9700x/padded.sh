#!/usr/bin/env bash
# padded.sh: speedtest1's layout inside its object varied (#2553 ties, a control for the shifts, which move the whole
# object by multiples of 16 bytes and so keep every function's offset mod 16): each compiler builds speedtest1 eight
# times, each with a non-static function of K stores (6 bytes each) put before the amalgamation, K = 0..7, which moves
# every later function by 6K bytes plus its own frame; each object is linked once (no padding object). Then round.sh's
# runs over the 16 executables (the "shifts" are K), ROUNDS_ST rounds, a hold of the lock per round, and analyze.c.
set -u
W=$HOME/buster-fast-bench/2553-claude-ties
P=$W/padded
export EXCLUSIVE_OWNER=claude-2553-ties EXCLUSIVE_TITLE="Tier 1 allocation: tied phi operands keep their registers (#2553)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
L=$HOME/buster-fast-bench/exclusive.sh
I=$W/inputs
SQLFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE"
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
HASH="1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739"
rm -rf $P && mkdir -p $P/src $P/exe $P/runs && cd $P || exit 1
ln -s $I inputs
for k in 0 1 2 3 4 5 6 7; do
    { printf 'void speedtest1_layout_pad(volatile int* p)\n{\n'; for s in $(seq 1 $k); do printf '    *p = 0;\n'; done; printf '}\n#include "speedtest1-unity.c"\n'; } > src/pad$k.c
done
cat > objects.sh <<OBJ
#!/usr/bin/env bash
unset CPATH C_INCLUDE_PATH
for t in base head; do for k in 0 1 2 3 4 5 6 7; do
    $W/\$t/build/compiler --tier1 -fno-asynchronous-unwind-tables $SQLFLAGS -I$I/sqlite -I$I/st -c -o $P/src/st-\$t-\$k.o $P/src/pad\$k.c || exit 1
    cc -o $P/exe/st-\$t-s\$k $P/src/st-\$t-\$k.o -lm || exit 1
done; done
OBJ
chmod +x objects.sh
$L ./objects.sh > objects.log 2>&1 || { echo "objects failed"; exit 1; }
cat > checks.sh <<CHK
#!/usr/bin/env bash
for e in $P/exe/st-*; do
    d=\$(mktemp -d /dev/shm/st2553q.XXXXXX) && mkdir \$d/db \$d/tmp && cd \$d/db && SQLITE_TMPDIR=\$d/tmp \$e $STOPTS --verify speedtest1.db > $P/check.txt 2>&1; rc=\$?; cd $P; rm -rf \$d
    if [ \$rc = 0 ] && grep -qx "Verification Hash: $HASH" $P/check.txt; then echo "\$(basename \$e) ok"; else echo "\$(basename \$e) failed:\$rc"; fi
done
CHK
chmod +x checks.sh
$L ./checks.sh > checks.txt
grep -vq ' ok$' checks.txt && { echo "checks failed"; exit 1; }
for e in exe/*; do echo "$e $(nm $e | awk '$3=="sqlite3VdbeExec"||$3=="substrFunc"||$3=="sqlite3RunParser"||$3=="yy_reduce" {printf "%s=%s ", $3, $1}')"; done > addresses.txt
# round.sh and time2.sh, pointed at this directory: Lua has no orders here, so its rounds run nothing.
sed "s|^W=.*|W=$P|" $W/round.sh > round.sh
sed "s|^W=.*|W=$P|" $W/time2.sh > time2.sh
chmod +x round.sh time2.sh
: > orders.txt
ROUNDS_LUA=0 ROUNDS_ST=${ROUNDS_ST:-9} ./time2.sh
cc -O2 -o analyze $W/analyze.c -lm
./analyze < runs/runs.txt > analysis.txt 2>&1
echo "padded done"
