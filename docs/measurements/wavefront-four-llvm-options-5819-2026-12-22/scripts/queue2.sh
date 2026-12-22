#!/usr/bin/env bash
# queue2.sh: the other two drivers, one lock hold per run.
cd "$HOME/buster-fast-bench/5819-claude" || exit 1
run() { n="$1"; shift; scripts/lock.sh "$@" > "out/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
run objid-wf scripts/objid.sh buster-wf
run optbuild scripts/optbuild.sh && run optid scripts/optid.sh || exit 1
for p in 0 48 1040; do for c in sqlite lua musl; do run "optpair_${p}_$c" scripts/optpair.sh $p $c; done; done
echo done
