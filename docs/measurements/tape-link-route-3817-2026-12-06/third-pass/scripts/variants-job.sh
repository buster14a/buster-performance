#!/bin/bash
# variants-job.sh BUNDLE ROUNDS NAME:REF:TREE...: G2's plain -c for variants of the head's tape_cc_discard. Each
# variant's tree is fetched from BUNDLE and built (Release, a lock hold each); then, in one hold, ROUNDS rounds (after a
# warm-up round) of `compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2 for the base, the head and each variant, the
# order rotating by round, counted as link-job.sh counts plain.base and plain.head. R names the results' directory
# (variants by default) and PREBUILT earlier calls' variants to count again beside the new ones.
set -uo pipefail
. "$(dirname "$0")/common.sh"
bundle=$1 rounds=$2
shift 2
r=$W/results/${R:-variants}
mkdir -p $r $W/lists $T
names="base head ${PREBUILT:-}"
for v in "$@"; do
    name=${v%%:*}
    rest=${v#*:}
    ref=${rest%%:*}
    tree=${rest#*:}
    git -C $W/tree fetch -q "$bundle" "$ref" || { echo "$name: no $ref"; exit 1; }
    git -C $W/tree checkout -q --detach FETCH_HEAD
    [ "$(git -C $W/tree rev-parse HEAD^{tree})" = $tree ] || { echo "$name: not $tree"; exit 1; }
    (cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > $r/build.$name.log 2>&1
    cp $W/tree/build/compiler $W/compiler-$name || { echo "$name: no build"; exit 1; }
    rm -rf $W/tree/build
    echo $tree > $r/$name.tree
    names="$names $name"
done
flags=$(program_flags speedtest1)
for k in $names; do
    echo "$W/compiler-$k $flags -c $SQLITE/sqlite3.c -o sqlite3.o" > $W/lists/variants.plain.$k
done
inner()
{
    count=$(echo $names | wc -w)
    for i in $(seq 0 $rounds); do
        k=0
        while [ $k -lt $count ]; do
            c=$(echo $names | cut -d' ' -f$(( (k + i) % count + 1 )))
            o=$T/run/variants/$c.$i
            mkdir -p $o $T/cache/$c
            XDG_CACHE_HOME=$T/cache/$c taskset -c 2 perf stat -x, -o $r/plain.$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- $W/runlist -C $o -s $r/plain.$c.status.$i $W/lists/variants.plain.$c > $r/plain.$c.wall.$i 2> $r/plain.$c.stderr.$i
            sha256sum $o/sqlite3.o | cut -c1-16 > $r/plain.$c.object.$i
            rm -rf $o
            k=$((k + 1))
        done
    done
}
export -f inner
export W T r rounds names
$LOCK timeout -k 15 300 bash -c inner > $r/hold.log 2>&1
touch $r/done
echo variants-done
