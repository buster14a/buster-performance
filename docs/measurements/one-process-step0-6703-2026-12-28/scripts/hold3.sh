#!/bin/bash
# hold3: a new engine in the old one's memory (reuse=1), and a first engine whose pages are ready to be written (prefault=)
set -u; prlimit --core=1:1 --pid $$; cd "$(dirname "$0")"; O=${O:-out3}; mkdir -p "$O"; . ./common.sh; host; rm -rf -- "$T"; mkdir -p "$T"
STUB_REF=$T/ref BUSTER_TOOLCHAIN=${TC:-ci} ./build.sh "$D/repo" "$CLANG" "$D/bin" || exit 1; echo "built $(date -u +%T)"
programs && corpora || exit 1
c=musl; plan $c list; plan $c count shares=count; plan $c dirfirst order=dirfirst; plan lua list; plan lua count shares=count; plan lua weight shares=weight 2>/dev/null
# the pages that engines use, learned from musl alone, with small pages; Lua gets the same list
mkdir -p "$T/l"; (cd "$T/l" && taskset -c 0-7 "$D/bin/thp" off "$T/bin/probe" --probe "$T/musl/plans/dirfirst.plan" fresh=0 learn="$T/pages") || exit 1; cp "$T/pages" "$O/pages"; awk '{s+=$4} END{print NR" ranges, "s" pages ready"}' "$T/pages"
K="reuse=1 prefault=$T/pages"
for s in "$K" "$K fresh=2"; do echo "check $c dirfirst $s"; CPUS=0-7 bin/thp off src/check.sh "$T/$c" "$NINJA" "$T/bin/probe" "$T/$c/plans/dirfirst.plan" $s || exit 1; done
arms_musl() { local c=musl; ARMS=()
  split_arm p8 $c fresh small count pin; probe_arm one $c fresh small dirfirst all; probe_arm one.reuse $c fresh small dirfirst all reuse=1; probe_arm one.ready $c fresh small dirfirst all prefault=$T/pages
  probe_arm one.both $c fresh small dirfirst all $K; probe_arm one.both.list $c fresh small list all $K; probe_arm one.both.pin $c fresh small dirfirst pin $K; probe_arm one.both.huge $c fresh huge dirfirst all $K; probe_arm d.cheap.both $c fresh small dirfirst all $K fresh=2
  probe_arm d.dirs.both $c dirs small list all $K; probe_arm d.nodeps.both $c fresh small dirfirst all $K deps=0
  split_arm o.p8 $c over small count pin; probe_arm o.one $c over small list all; probe_arm o.both $c over small list all $K; probe_arm o.both.nologs $c over small list all $K logs=0 deps=0; probe_arm o.both.own $c over small list all $K files=1 cred=1; }
arms_lua() { local c=lua; ARMS=(); split_arm p8 $c fresh small count pin; split_arm p8w $c fresh small weight pin; probe_arm one $c fresh small list all; probe_arm one.both $c fresh small list all $K; probe_arm one.both.huge $c fresh huge list all $K; probe_arm o.both $c over small list all $K; split_arm o.p8w $c over small weight pin; }
for c in musl lua; do arms_$c; taskset -c ${TIMER:-15} bin/arms ${R1:-14} $O/reuse.$c.wall.tsv wall "${ARMS[@]}" || exit 1; taskset -c ${TIMER:-15} bin/arms ${R2:-6} $O/reuse.$c.count.tsv count "${ARMS[@]}" || echo "count $c FAILED"; echo "$c $(date -u +%T)"; done
one() { cat > "$T/$1.sh" <<X
cd $T/t/musl.$2; for ((i=0;i<${LOOPS:-40};i++)); do $5 rm -f .ninja_log .ninja_deps .buster_lock; $T/bin/probe --probe $T/musl/plans/$3.plan $4 || exit 1; done
X
}
one over o.both list "$K" ""; one fresh one.both dirfirst "$K" "rm -rf obj;"
prof() { local n=$1 z=$2 comm=$3; taskset -c 0-7 perf record -q -e cycles -c 400003 -g -o "$T/perf.data" -- bin/thp $z bash "$T/$n.sh" > /dev/null 2> $O/prof.$n.$z.err
  { echo "# $n $z, ${LOOPS:-40} runs, a sample is 400003 cycles"; perf report -i "$T/perf.data" --no-children --comm $comm --sort sym -n --stdio -g none 2>/dev/null | grep -v '^#' | grep . | head -90; } > $O/prof.$n.$z.self.txt
  { echo "# $n $z, kernel symbols by caller"; perf report -i "$T/perf.data" --no-children --comm $comm --sort sym --stdio -g caller,0.5,callee --max-stack 14 --symbol-filter=smp_call_function_many_cond 2>/dev/null | grep -v '^#' | head -120; } > $O/prof.$n.$z.ipi.txt; rm -f "$T/perf.data"; echo "prof $n $z $(date -u +%T)"; }
prof over off probe; prof fresh off probe
host; echo "hold3 done"
