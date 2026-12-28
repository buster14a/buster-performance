#!/bin/bash
# hold1: build, references, plans, checks, the proof of CPUs, a pilot of all arms and a profile of the candidate
set -u; prlimit --core=1:1 --pid $$; cd "$(dirname "$0")"; mkdir -p out; . ./common.sh; host; rm -rf -- "$T"; mkdir -p "$T"
STUB_REF=$T/ref BUSTER_TOOLCHAIN=ci ./build.sh "$D/repo" "$CLANG" "$D/bin" || exit 1; echo "built $(date -u +%T)"
programs && corpora || exit 1
for c in musl lua; do plan $c list; plan $c count shares=count; done
mkdir -p "$T/r"; (cd "$T/r" && taskset -c 0-7 "$T/bin/probe" --probe "$T/musl/plans/list.plan" rank="$D/out/musl.rank") || exit 1
for o in pre preshare dirfirst; do plan musl $o order=$o rank="$D/out/musl.rank"; done; plan musl sets40 sets=40; plan musl list1 lanes=1; plan lua list1 lanes=1
for c in musl lua; do for p in list $([ $c = musl ] && echo dirfirst sets40); do for s in "" "fresh=2" "fresh=3 files=1"; do echo "check $c $p $s"; CPUS=0-7 src/check.sh "$T/$c" "$NINJA" "$T/bin/probe" "$T/$c/plans/$p.plan" $s || exit 1; done; done; done
arms_musl() { local c=musl; ARMS=()
  ninja_arm ninja $c fresh huge build ${1:-4}; ninja_arm stub $c fresh huge stub ${1:-4}
  split_arm p8.count.pin $c fresh small count pin; split_arm p8.weight.pin $c fresh small weight pin; split_arm p8.count.all $c fresh small count all; split_arm p8.count.huge $c fresh huge count pin
  probe_arm one.list $c fresh small list all; probe_arm one.list.huge $c fresh huge list all; probe_arm one.list.pin $c fresh small list pin; probe_arm one.preshare $c fresh small preshare all; probe_arm one.dirfirst $c fresh small dirfirst all
  probe_arm one.pre $c fresh small pre all; probe_arm one.queue $c fresh small list all queue=1; probe_arm one.queue.pre $c fresh small pre all queue=1
  probe_arm d.cheap $c fresh small list all fresh=2; probe_arm d.cheap.dirfirst $c fresh small dirfirst all fresh=2; probe_arm d.keep $c fresh small list all fresh=3; probe_arm d.keep.files $c fresh small list all fresh=3 files=1; probe_arm d.none $c fresh small list all fresh=0; probe_arm d.dirs $c dirs small list all
  probe_arm d.nodeps $c fresh small list all deps=0; probe_arm o.list $c over small list all; probe_arm o.files $c over small list all files=1; probe_arm o.nologs $c over small list all logs=0 deps=0; probe_arm o.preshare $c over small preshare all; split_arm o.p8 $c over small count pin; }
arms_lua() { local c=lua; ARMS=()
  ninja_arm ninja $c fresh huge build ${1:-4}; ninja_arm stub $c fresh huge stub ${1:-4}; split_arm p8.count.pin $c fresh small count pin; split_arm p8.weight.pin $c fresh small weight pin; split_arm p8.count.huge $c fresh huge count pin
  probe_arm one.list $c fresh small list all; probe_arm one.list.huge $c fresh huge list all; probe_arm one.queue $c fresh small list all queue=1 runmin=1 runmax=1; probe_arm o.list $c over small list all; split_arm o.p8 $c over small count pin; }
for c in musl lua; do arms_$c 1; echo "== proof $c"; taskset -c 15 bin/arms 1 out/proof.$c.tsv proof "${ARMS[@]}" || exit 1; done
for c in musl lua; do arms_$c 6; taskset -c 15 bin/arms 12 out/pilot.$c.wall.tsv wall "${ARMS[@]}" || exit 1; echo "wall $c $(date -u +%T)"; done
for c in musl lua; do arms_$c 6; taskset -c 15 bin/arms 5 out/pilot.$c.count.tsv count "${ARMS[@]}" || echo "count $c FAILED"; echo "count $c $(date -u +%T)"; done
cd "$T/t/musl.o.list" && cat > "$T/loop.sh" <<X
for ((i=0;i<60;i++)); do rm -f .ninja_log .ninja_deps .buster_lock; $T/bin/probe --probe $T/musl/plans/list.plan || exit 1; done
X
taskset -c 0-7 perf record -q -F 15000 -g -o "$T/perf.o" -- bash "$T/loop.sh" > /dev/null 2>&1; perf report -i "$T/perf.o" --no-children --comm probe --sort sym --stdio -g none 2>/dev/null | grep -v '^#' | grep . | head -45 > "$D/out/profile.over.txt"
cd "$T/t/musl.one.list" && sed -i 's/rm -f/rm -rf obj; rm -f/' "$T/loop.sh"; taskset -c 0-7 perf record -q -F 15000 -g -o "$T/perf.f" -- bash "$T/loop.sh" > /dev/null 2>&1; perf report -i "$T/perf.f" --no-children --comm probe --sort sym --stdio -g none 2>/dev/null | grep -v '^#' | grep . | head -45 > "$D/out/profile.fresh.txt"
cd "$D"; for f in over fresh; do perf report -i "$T/perf.${f:0:1}" --no-children --comm probe --sort sym --stdio -g caller,0.5,callee --max-stack 12 2>/dev/null | grep -v '^#' | head -160 > out/callers.$f.txt; done; rm -f "$T"/perf.*
host; echo "hold1 done"
