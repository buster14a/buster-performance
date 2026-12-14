# common.sh: the workspace and lock settings every step reads.
W=$HOME/buster-fast-bench/2553-claude-rebase
export EXCLUSIVE_OWNER=claude-2553-rebase EXCLUSIVE_TITLE="Tier 1 selection: folded reads of a loop's value through its next value (#2553)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2553
L=$HOME/buster-fast-bench/exclusive.sh
I=$W/inputs
SHIFTS="0 528 1056 1584 2112 2640 3168 3696"
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
HASH="1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739"
SQLFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE"
log() { echo "$(date -u +%FT%TZ) $*" >> $W/chain.log; }
