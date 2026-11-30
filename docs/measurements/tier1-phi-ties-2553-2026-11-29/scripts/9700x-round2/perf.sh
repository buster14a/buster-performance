#!/usr/bin/env bash
# perf.sh: cycles:u profiles of speedtest1 (shift 0), base and head, 20 runs each from fresh databases, pinned to CPU 2,
# one hold of the lock per revision; then each symbol's share, side by side.
set -u
W=$HOME/buster-fast-bench/2553-claude-ties2
export EXCLUSIVE_OWNER=claude-2553-ties2 EXCLUSIVE_TITLE="Tier 1 allocation: tied phi operands keep their registers (#2553)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
L=$HOME/buster-fast-bench/exclusive.sh
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
mkdir -p $W/perf && cd $W/perf || exit 1
cat > runs.sh <<RUNS
#!/usr/bin/env bash
for i in \$(seq 1 20); do
    d=\$(mktemp -d /dev/shm/st2553v.XXXXXX) && mkdir \$d/db \$d/tmp && (cd \$d/db && SQLITE_TMPDIR=\$d/tmp \$1 $STOPTS speedtest1.db > /dev/null 2>&1); rm -rf \$d
done
RUNS
chmod +x runs.sh
for t in base head; do
    $L bash -c "taskset -c 2 perf record -q -e cycles:u -c 100000 -o $W/perf/st-$t.data -- $W/perf/runs.sh $W/exe/st-$t-s0 > /dev/null 2>&1"
    perf report -i st-$t.data --no-children --sort symbol --comm st-$t-s0 -q --percent-limit 0.05 2>/dev/null | sed 's/^ *//' > st-$t.txt
    echo "$t exit $?"
done
