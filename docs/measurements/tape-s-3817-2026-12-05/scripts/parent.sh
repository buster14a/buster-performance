#!/bin/bash
# measure-compile's own memory (the parent that forks each compile): its /proc status read in a loop on another CPU
# until it exits, the last read kept (VmHWM is its peak since its exec), with the run's wait4 peaks. sqlite3.c's
# default -c, the trees in turn, twice, each one run under the lock.
D=$(cd "$(dirname "$0")" && pwd)
export EXCLUSIVE_OWNER=claude-3817-S-wvj0l3 EXCLUSIVE_TITLE="tape -S of one C file (#3817 step 2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4255
X=~/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cat > "$D/parent-one.sh" <<'ONE'
#!/bin/bash
# parent-one.sh COMPILER OUT ARGUMENTS...: COMPILER measure-compile --runs 3 -- ARGUMENTS on CPU 2, its status polled
compiler=$1; out=$2; shift 2
taskset -c 2 "$compiler" measure-compile --runs 3 -- "$@" > "$out" 2>&1 &
pid=$!
last=""
while kill -0 "$pid" 2> /dev/null; do
    status=""
    while read -r key value rest; do
        case "$key" in VmHWM:|VmRSS:|RssAnon:|RssFile:|RssShmem:|AnonHugePages:) status="$status $key$value";; esac
    done < "/proc/$pid/status" 2> /dev/null
    [ -n "$status" ] && last="$status"
done
wait "$pid"
echo "exit $? last$last" >> "$out"
ONE
chmod +x "$D/parent-one.sh"
cd "$D/work/sqlite"
for i in 1 2; do
    for tree in base branch; do
        $X taskset -c 3 "$D/parent-one.sh" "$D/$tree/build/compiler" "$D/results/parent-$tree-$i.txt" -c -DSQLITE_OMIT_LOAD_EXTENSION \
            -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" 2> "$D/results/parent-$tree-$i.err"
        echo "parent $tree $i $?"
    done
done
echo parent-done
