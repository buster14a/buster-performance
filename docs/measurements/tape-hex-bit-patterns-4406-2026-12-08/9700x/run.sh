#!/usr/bin/env bash
# #4406 / #4407 timing: base (9662d4dde, main at the PR's merge) against head (21bf89244, TAPE_INT_PATTERN), Release builds, per-input lock holds.
set -uo pipefail
D=~/buster-fast-bench/4406-claude
X=~/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=claude-4406 EXCLUSIVE_LINK=buster14a/buster#4407
R=~/buster-fast-bench/tape-claude-ky3spc/raddebugger-tape-5b0d5f6
S=$(ls -d ~/buster-fast-bench/1340-codex-20261124/corpus/sqlite)
PAIRS=${PAIRS:-15}
cd "$D"
for tree in base head; do
    if [ ! -x $tree/build/compiler ]; then
        EXCLUSIVE_TITLE="tape hex constant timing ($tree Release build)" $X bash -c "cd $D/$tree && ./build.sh --config Release" > build-$tree.log 2>&1 || { echo "build $tree failed"; exit 1; }
    fi
    cp $tree/build/compiler bin-$tree
done
sha256sum bin-base bin-head > binaries.sha256
(cd $R && sha256sum --quiet --check SHA256SUMS) && echo "rad bundle verified"
sha256sum $S/sqlite3.c $S/shell.c > inputs.sha256
SQ=(-c -w -DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS -I$S)
source $R/options.sh
mkdir -p obj
cat > measure.sh <<'INNER'
#!/usr/bin/env bash
# measure.sh NAME DIR ARGS... : warmups, then PAIRS alternating base/head compiles pinned to CPU 2, perf counts each.
set -uo pipefail
name=$1; dir=$2; shift 2
D=~/buster-fast-bench/4406-claude
{ echo "== $name before"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context.log
cd "$dir"
for w in 1 2; do for t in base head; do taskset -c 2 $D/bin-$t "$@" -o $D/obj/$name-$t.o > /dev/null 2>&1; done; done
for i in $(seq 1 $PAIRS); do
    order="base head"; [ $((i % 2)) = 0 ] && order="head base"
    for t in $order; do
        perf stat -x, -e task-clock,cycles,instructions -o $D/obj/perf.txt -- taskset -c 2 $D/bin-$t "$@" -o $D/obj/$name-$t.o > /dev/null 2>&1
        st=$?
        tc=$(awk -F, '$3=="task-clock"{print $1}' $D/obj/perf.txt); cy=$(awk -F, '$3=="cycles"{print $1}' $D/obj/perf.txt); ins=$(awk -F, '$3=="instructions"{print $1}' $D/obj/perf.txt)
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$name" "$t" "$i" "$st" "$tc" "$cy" "$ins" >> $D/results.tsv
    done
done
for t in base head; do printf '%s\t%s\t%s\n' "$name" "$t" "$(LC_ALL=C readelf -p .comment $D/obj/$name-$t.o | grep -o 'buster[a-z ]*$' | head -1)" >> $D/paths.tsv; done
cmp -s $D/obj/$name-base.o $D/obj/$name-head.o && echo "$name same-object" >> $D/paths.tsv || echo "$name objects-differ" >> $D/paths.tsv
{ echo "== $name after"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context.log
INNER
chmod +x measure.sh
: > results.tsv; : > paths.tsv; : > context.log
export PAIRS
run() { EXCLUSIVE_TITLE="tape hex constant timing ($1)" $X timeout -k 5 500 ./measure.sh "$@" 2>> lock.log; }
run sqlite3 "$D" "${SQ[@]}" $S/sqlite3.c
run shell "$D" "${SQ[@]}" $S/shell.c
run assets "$R" -c --tape -w raddbg-assets.c
run metagen "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[0]}.c
run raddbg_server "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[1]}.c
run radbin "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[2]}.c
run radlink "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[3]}.c
run raddbg "$R/raddebugger/build" "${rad_flags[@]}" ../src/${rad_units[4]}.c
echo finished
