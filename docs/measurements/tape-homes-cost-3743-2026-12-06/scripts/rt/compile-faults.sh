#!/bin/bash
# compile-faults.sh (compile.sh with page faults counted) CORPUS ROUNDS CONFIG...: G1's compile with homes. One lock hold: a warm-up round 0 and ROUNDS timed rounds
# of CORPUS's list (sqlite: sqlite3.c; lua: Lua 5.4.8's 33 units; musl: musl's 1,355 units with its own flags; empty:
# an empty unit 500 times) by each configuration's plain -c, the order rotating a round, on CPU 2 under perf stat
# (outside taskset), through the runner, each into an empty tmpfs directory made outside the time. Then the medians of
# rounds 1 and up, a line a configuration, into results/compile-m23/CORPUS.tsv.
set -uo pipefail
. "$(dirname "$0")/common.sh"
corpus=$1 rounds=$2
shift 2
CONFIGS="$*"
EMPTY=$HOME/buster-fast-bench/3820-claude-g1/empty.c
out=$W/results/compile-m23/$corpus
mkdir -p $out $W/lists
for c in $CONFIGS; do
    cc=$(config_cc $c)
    case $corpus in
        sqlite) echo "$cc $sqlite_flags -c $SQLITE/sqlite3.c -o sqlite3.o" ;;
        lua) for u in $lua_units; do echo "$cc $lua_flags -c $LUA/$u.c -o $u.o"; done ;;
        musl) while read -r u; do echo "$cc $musl_flags -c $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < $O/lists/musl.units ;;
        empty) for i in $(seq 1 500); do echo "$cc -c $EMPTY -o empty.o"; done ;;
        *) echo "unknown corpus $corpus"; exit 1 ;;
    esac > $W/lists/$corpus.$c
done
inner()
{
    snapshot before
    set -- $CONFIGS
    n=$#
    for r in $(seq 0 $rounds); do
        order=
        for i in $(seq 0 $((n - 1))); do
            k=$(( (i + r) % n + 1 ))
            order="$order ${!k}"
        done
        for c in $order; do
            o=$W/cobj/$corpus/$c.$r
            rm -rf "${o:?}"
            mkdir -p $o
            perf stat -x, -o $out/$c.$r.perf -e task-clock,cycles:u,instructions:u,cycles:k,page-faults -- taskset -c 2 $RUNLIST -C $o -s $out/$c.$r.status $W/lists/$corpus.$c > $out/$c.$r.wall 2> $out/$c.$r.stderr
            rm -rf "${o:?}"
        done
    done
    snapshot after
}
export -f inner snapshot
export W O out corpus rounds CONFIGS RUNLIST
$LOCK timeout -k 15 900 bash -c inner > $out/hold.log 2>&1
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
{
    printf 'compile\tconfig\truns\ttask-clock ms\tcycles:u\tinstructions:u\tcycles:k\tpage-faults\n'
    for c in $CONFIGS; do
        files=$(ls $out/$c.*.perf | grep -v '\.0\.perf$')
        printf '%s\t%s\t%s' $corpus $c $(echo "$files" | wc -l)
        for e in task-clock cycles:u instructions:u cycles:k page-faults; do
            printf '\t%s' "$(for f in $files; do field $e $f; done | median)"
        done
        printf '\n'
    done
} > $W/results/compile-m23/$corpus.tsv
cat $W/results/compile-m23/$corpus.tsv
