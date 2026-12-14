W=$HOME/buster-fast-bench/3894-claude
export EXCLUSIVE_OWNER=claude-3894 EXCLUSIVE_TITLE="Tier 1: sqlite3VdbeExec's instruction-cache misses (#3894)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3894
L=$HOME/buster-fast-bench/exclusive.sh
I=$W/inputs
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
STFLAGS="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE"
# st_perf EXE OUT PERFARGS...: speedtest1 (ASLR off) from a fresh database on tmpfs, pinned to CPU 2, under perf
# PERFARGS -o OUT (OUT absolute).
st_perf() {
    local e=$1 o=$2; shift 2
    local d; d=$(mktemp -d /dev/shm/st3894.XXXXXX) && mkdir $d/db $d/tmp
    (cd $d/db && SQLITE_TMPDIR=$d/tmp taskset -c 2 perf "$@" -o $o -- setarch x86_64 -R $e $STOPTS speedtest1.db > /dev/null 2> $d/err; rc=$?; [ $rc = 0 ] || { echo "st_perf $e rc=$rc"; head -5 $d/err; }; exit $rc)
    local rc=$?
    rm -rf $d
    return $rc
}
fields() { awk -F, '/^[0-9]/ { n = $3; sub(/:u$/, "", n); printf "%s=%s ", n, $1 }' $1; }
