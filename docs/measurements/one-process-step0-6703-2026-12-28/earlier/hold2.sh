#!/bin/bash
# hold2: small and huge pages for the main arms (hold1's timer lost that setting), a lane's own files, and profiles of both sides
set -u; prlimit --core=1:1 --pid $$; cd "$(dirname "$0")"; O=${O:-out2}; mkdir -p "$O"; . ./common.sh; host; rm -rf -- "$T"; mkdir -p "$T"
STUB_REF=$T/ref BUSTER_TOOLCHAIN=${TC:-ci} ./build.sh "$D/repo" "$CLANG" "$D/bin" || exit 1; echo "built $(date -u +%T)"
programs && corpora || exit 1
c=musl; plan $c list; plan $c count shares=count; plan $c dirfirst order=dirfirst; plan lua list; plan lua count shares=count
for s in "" "fresh=2"; do echo "check $c dirfirst $s"; CPUS=0-7 src/check.sh "$T/$c" "$NINJA" "$T/bin/probe" "$T/$c/plans/dirfirst.plan" $s || exit 1; done
arms_musl() { local c=musl z; ARMS=(); for z in small huge; do
  split_arm p8.$z $c fresh $z count pin; probe_arm one.dirfirst.$z $c fresh $z dirfirst all; probe_arm one.list.$z $c fresh $z list all; probe_arm d.cheap.dirfirst.$z $c fresh $z dirfirst all fresh=2; probe_arm d.keep.$z $c fresh $z dirfirst all fresh=3
  split_arm o.p8.$z $c over $z count pin; probe_arm o.list.$z $c over $z list all; probe_arm o.nologs.$z $c over $z list all logs=0 deps=0; probe_arm o.own.$z $c over $z list all files=1 cred=1; probe_arm o.nologs.own.$z $c over $z list all logs=0 deps=0 files=1 cred=1; done
  probe_arm o.sharedlogs.small $c over small list all ownlogs=0; }
arms_lua() { local c=lua z; ARMS=(); for z in small huge; do split_arm p8.$z $c fresh $z count pin; split_arm p8w.$z $c fresh $z weight pin; probe_arm one.$z $c fresh $z list all; done; }
for c in musl lua; do arms_$c; taskset -c ${TIMER:-15} bin/arms ${R1:-12} $O/pages.$c.wall.tsv wall "${ARMS[@]}" || exit 1; taskset -c ${TIMER:-15} bin/arms ${R2:-5} $O/pages.$c.count.tsv count "${ARMS[@]}" || echo "count $c FAILED"; echo "$c $(date -u +%T)"; done
# profiles, each over many runs in one kept tree
cat > "$T/p8.sh" <<X
cd $T/t/musl.o.p8.small; for ((i=0;i<${LOOPS:-40};i++)); do for k in 0 1 2 3 4 5 6 7; do mapfile -t a < $T/musl/count\$k.args; taskset -c \$((k % ${NCPU:-8})) "\${a[@]}" & done; wait; done
X
one() { cat > "$T/$1.sh" <<X
cd $T/t/musl.$2; for ((i=0;i<${LOOPS:-40};i++)); do $5 rm -f .ninja_log .ninja_deps .buster_lock; $T/bin/probe --probe $T/musl/plans/$3.plan $4 || exit 1; done
X
}
one one o.list.small list "" ""; one nologs o.nologs.small list "logs=0 deps=0" ""; one fresh one.dirfirst.small dirfirst "" "rm -rf obj;"; one cheap d.cheap.dirfirst.small dirfirst "fresh=2" "rm -rf obj;"
prof() { local n=$1 z=$2 comm=$3; taskset -c 0-7 perf record -q -e cycles -c 400003 -g -o "$T/perf.data" -- bin/thp $z bash "$T/$n.sh" > /dev/null 2> $O/prof.$n.$z.err
  { echo "# $n $z, ${LOOPS:-40} runs, a sample is 400003 cycles"; perf report -i "$T/perf.data" --no-children --comm $comm --sort sym -n --stdio -g none 2>/dev/null | grep -v '^#' | grep . | head -90; } > $O/prof.$n.$z.self.txt
  { echo "# $n $z, with callees"; perf report -i "$T/perf.data" --children --comm $comm --sort sym -n --stdio -g none 2>/dev/null | grep -v '^#' | grep '\[k\]' | head -150; } > $O/prof.$n.$z.callees.txt; rm -f "$T/perf.data"; echo "prof $n $z $(date -u +%T)"; }
prof p8 off buster-cc; prof nologs off probe; prof one off probe; prof fresh off probe; prof fresh on probe; prof cheap off probe
host; echo "hold2 done"
