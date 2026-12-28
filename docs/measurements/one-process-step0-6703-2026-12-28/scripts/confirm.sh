#!/bin/bash
# confirm.sh NAME: one hold of the experiment with new copies of all programs. The record has three of them.
set -u; prlimit --core=1:1 --pid $$; cd "$(dirname "$0")"; N=${1:?name}; O=${O:-confirm}; mkdir -p "$O"; . ./common.sh; host; rm -rf -- "$T"; mkdir -p "$T"
STUB_REF=$T/ref BUSTER_TOOLCHAIN=${TC:-ci} ./build.sh "$D/repo" "$CLANG" "$D/bin" || exit 1; echo "built $(date -u +%T)"
programs && corpora || exit 1
for c in musl lua; do plan $c list; plan $c count shares=count; plan $c weight shares=weight; done
mkdir -p "$T/r"; (cd "$T/r" && taskset -c 0-7 "$T/bin/probe" --probe "$T/musl/plans/list.plan" rank="$T/musl.rank") || exit 1
plan musl dirfirst order=dirfirst; plan musl preshare order=preshare rank="$T/musl.rank"; plan musl sets40 sets=40
# the pages that an engine reads before it writes them, found with musl in the container (src/faults.py needs root). Lua gets the same list
cp "$D/src/ready.pages" "$T/pages" || exit 1; awk '{s+=$4} END{print NR" ranges, "s" pages ready"}' "$T/pages"
K="reuse=1 prefault=$T/pages"
check() { echo "check $1 $2 $3"; CPUS=0-7 bin/thp off src/check.sh "$T/$1" "$NINJA" "$T/bin/probe" "$T/$1/plans/$2.plan" $3 || exit 1; }
for p in dirfirst preshare list sets40; do check musl $p "$K"; done; check musl dirfirst ""; check musl dirfirst "$K fresh=2"; check lua list "$K"; check lua list ""
E=${E:-5}
arms_musl() { local c=musl; ARMS=()
  ninja_arm 1.ninja $c fresh huge build $E; ninja_arm 2.stub $c fresh huge stub $E; replay_arm 2.copying $c fresh 8
  split_arm 3.processes $c fresh small count pin; split_arm 3.processes.any $c fresh small count all; split_arm 3.processes.huge $c fresh huge count pin
  probe_arm 4.candidate $c fresh small dirfirst all $K; probe_arm 4.candidate.pin $c fresh small dirfirst pin $K; probe_arm 4.candidate.huge $c fresh huge dirfirst all $K; probe_arm 4.by.list $c fresh small list all $K; probe_arm 4.by.includes $c fresh small preshare all $K
  probe_arm 4.unmapping $c fresh small dirfirst all; probe_arm d.cheap $c fresh small dirfirst all $K fresh=2; probe_arm d.dirs $c dirs small dirfirst all $K; probe_arm d.nodeps $c fresh small dirfirst all $K deps=0
  probe_arm d.populate $c fresh small dirfirst all $K touch=0; probe_arm d.noready $c fresh small dirfirst all reuse=1; probe_arm d.sets40 $c fresh small sets40 all $K; probe_arm d.giveback $c fresh small dirfirst all $K giveback=1; probe_arm d.map16k $c fresh small dirfirst all $K maplimit=16384; probe_arm d.mapnone $c fresh small dirfirst all $K maplimit=1073741824
  ninja_arm o.ninja $c over huge build $E; split_arm o.processes $c over small count pin; probe_arm o.candidate $c over small dirfirst all $K; probe_arm o.unmapping $c over small dirfirst all; }
arms_lua() { local c=lua; ARMS=()
  ninja_arm 1.ninja $c fresh huge build $E; ninja_arm 2.stub $c fresh huge stub $E; replay_arm 2.copying $c fresh 8
  split_arm 3.processes $c fresh small weight pin; split_arm 3.processes.count $c fresh small count pin; split_arm 3.processes.any $c fresh small weight all; split_arm 3.processes.huge $c fresh huge weight pin
  probe_arm 4.candidate $c fresh small list all $K; probe_arm 4.candidate.pin $c fresh small list pin $K; probe_arm 4.candidate.huge $c fresh huge list all $K; probe_arm 4.unmapping $c fresh small list all; probe_arm d.nodeps $c fresh small list all $K deps=0; probe_arm d.giveback $c fresh small list all $K giveback=1
  ninja_arm o.ninja $c over huge build $E; split_arm o.processes $c over small weight pin; probe_arm o.candidate $c over small list all $K; }
if [ "${PROOF:-1}" = 1 ]; then E=1; for c in musl lua; do arms_$c; echo "== proof $c"; taskset -c ${TIMER:-15} bin/arms 1 "$T/proof.tsv" proof "${ARMS[@]}" || exit 1; done; E=5; fi
for c in musl lua; do arms_$c; taskset -c ${TIMER:-15} bin/arms ${R1:-15} $O/$N.$c.wall.tsv wall "${ARMS[@]}" || exit 1; echo "wall $c $(date -u +%T)"; done
for c in musl lua; do arms_$c; taskset -c ${TIMER:-15} bin/arms ${R2:-5} $O/$N.$c.count.tsv count "${ARMS[@]}" || echo "count $c FAILED"; echo "count $c $(date -u +%T)"; done
host; rm -rf -- "$T"; echo "confirm $N done"
