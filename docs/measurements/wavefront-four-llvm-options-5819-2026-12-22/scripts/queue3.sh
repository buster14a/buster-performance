#!/usr/bin/env bash
# queue3.sh: the optimizing driver at the final head, 25 rounds, and its counters; one lock hold per run.
cd "$HOME/buster-fast-bench/5819-claude" || exit 1; export REPS=25
while [ "$(tail -1 queue.log)" != done ]; do sleep 1; done
run() { n="$1"; shift; scripts/lock.sh "$@" > "out/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
run objid-wf scripts/objid.sh buster-wf
run optbuild scripts/optbuild.sh && run optid scripts/optid.sh || exit 1
for p in 1040 0 48; do for c in musl sqlite lua; do run "optpair_${p}_$c" scripts/optpair.sh $p $c; done; done
for c in musl sqlite lua; do run optcount_$c scripts/optcount.sh $c; done
echo done
