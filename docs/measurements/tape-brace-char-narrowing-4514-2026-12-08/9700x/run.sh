#!/usr/bin/env bash
# #4514 timing: base (cc041060f, main) against head (86c810f94, a brace's char elements' same-width constants quiet),
# Release builds, per-input lock holds. #4406's method (tape-hex-bit-patterns-4406-2026-12-08), with two generated
# tables of 1 MiB decimal entries in 0..255: signed char's, which base leaves and head writes, and unsigned char's,
# which both write.
set -uo pipefail
D=~/buster-fast-bench/4514-claude
X=~/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-4514 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4514
R=~/buster-fast-bench/tape-claude-ky3spc/raddebugger-tape-5b0d5f6
S=$(ls -d ~/buster-fast-bench/1340-codex-20261124/corpus/sqlite)
PAIRS=${PAIRS:-31}
cd "$D"
for tree in base head; do
    if [ ! -x $tree/build/compiler ]; then
        EXCLUSIVE_TITLE="tape brace char constants timing ($tree Release build)" $X bash -c "cd $D/$tree && ./build.sh --config Release" > build-$tree.log 2>&1 || { echo "build $tree failed"; exit 1; }
    fi
    cp $tree/build/compiler bin-$tree
done
git -C base log --oneline -1 > revisions.txt; git -C head log --oneline -1 >> revisions.txt
sha256sum bin-base bin-head > binaries.sha256
(cd $R && sha256sum --quiet --check SHA256SUMS) && echo "rad bundle verified"
for t in schar uchar; do
    k=signed; [ $t = uchar ] && k=unsigned
    LC_ALL=C awk -v k=$k 'BEGIN { printf "%s char table[1048576] = {", k; for (i = 0; i < 1048576; i++) printf "%s%d", (i == 0 ? "\n    " : i % 32 ? ", " : ",\n    "), (i * 37 + 11) % 256; print "\n};" }' > table-$t.c
done
sha256sum $S/sqlite3.c $S/shell.c table-schar.c table-uchar.c > inputs.sha256
SQ=(-c -w -DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS -I$S)
source $R/options.sh
mkdir -p obj
: > results.tsv; : > paths.tsv; : > context.log
export PAIRS
run() { EXCLUSIVE_TITLE="tape brace char constants timing ($1)" $X timeout -k 5 500 $D/measure.sh "$@" 2>> lock.log; }
run sqlite3 "$D" "${SQ[@]}" $S/sqlite3.c
run shell "$D" "${SQ[@]}" $S/shell.c
run assets "$R" -c --tape -w raddbg-assets.c
run metagen "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[0]}.c
run raddbg_server "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[1]}.c
run radbin "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[2]}.c
run radlink "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[3]}.c
run raddbg "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[4]}.c
run table-schar "$D" -c -w table-schar.c
run table-uchar "$D" -c -w table-uchar.c
echo finished
