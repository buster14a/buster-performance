#!/usr/bin/env bash
# queue.sh: the whole comparison, one lock hold per run.
cd "$HOME/buster-fast-bench/5819-claude" || exit 1
run() { n="$1"; shift; scripts/lock.sh "$@" > "out/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
run build-base scripts/build.sh base && run build-head scripts/build.sh head || exit 1
run objid-cc scripts/objid.sh buster-wf-cc
for p in 0 48 1040; do for c in sqlite shell lua raddbg radbin lnk musl; do run "pair_${p}_$c" scripts/pair.sh $p $c; done; done

echo done
