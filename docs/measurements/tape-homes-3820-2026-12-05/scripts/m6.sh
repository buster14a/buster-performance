#!/bin/bash
# m6.sh: replaces m4 and m5. m4's homes5 build failed (the host's shared /tmp tmpfs was full), and m5 waited for m4's
# done. m5 is retired first: its patch is renamed final.patch and m4.log is given its done, so m5's tree fails at the
# patch before it takes the lock (its copies of the results so far, runtime-m4 and compile-m4, go). Then #4200's homes at main fe606dc7: homes5 (the census follows `&((x))`, interns
# setjmp's family late) and homes6 (tree final: a member or an element after `&(x)` leaves x its home, and a name past a
# census step is read by the step that sees its `&`, so that Lua's luaV_execute keeps ra in a register) built, their
# programs' objects and outputs with tape2's (main2); 21 rounds of each program by direct, tape2, homes5 and homes6;
# then G1's compile (sqlite3.c, Lua's units, an empty unit 500 times: 11 rounds; musl's units: 5) by direct, tape2 and
# homes6.
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
. $S/common.sh
[ -f $W/patches/homes6.patch ] && mv $W/patches/homes6.patch $W/patches/final.patch
grep -q '^homes6	' $W/configs.tsv || printf 'homes6\tfinal\t-\n' >> $W/configs.tsv
echo "done (stopped at homes5's build: m6.sh replaces m4 and m5)" >> $W/m4.log
for i in $(seq 120); do grep -q 'patch failed\|build failed' $W/m5.log 2>/dev/null && break; sleep 5; done
echo "m5: $(tail -1 $W/m5.log)"
rm -rf "${TREES:?}/homes6" "${W:?}/results/runtime-m4" "${W:?}/results/compile-m4"
[ -d $W/results/runtime-m1 ] || cp -a $W/results/runtime $W/results/runtime-m1
[ -d $W/results/compile-m2 ] || cp -a $W/results/compile $W/results/compile-m2
$S/tree.sh main2 fe606dc70c9dcefaac26b3fd87522a5acd6368c0 || exit 1
$S/tree.sh homes5 fe606dc70c9dcefaac26b3fd87522a5acd6368c0 $W/patches/homes5.patch || exit 1
$S/tree.sh final fe606dc70c9dcefaac26b3fd87522a5acd6368c0 $W/patches/final.patch || exit 1
$S/objects.sh tape2 homes5 homes6
echo "== quality"; for c in tape2 homes5 homes6; do echo "$c: $(grep -c FAILED $W/results/quality/build.$c.log) failed"; cat $W/results/quality/check.$c.log; done
for p in calls arithmetic musl closures strings tables speedtest1; do
    $S/run.sh $p 21 direct tape2 homes5 homes6
done
$S/summarize.sh direct,tape2,homes5,homes6 calls arithmetic musl closures strings tables speedtest1 | tee $W/results/runtime-m6.tsv
for corpus in sqlite lua empty; do $S/compile.sh $corpus 11 direct tape2 homes6; done
$S/compile.sh musl 5 direct tape2 homes6
echo done
