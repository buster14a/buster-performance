#!/usr/bin/env bash
# queue1.sh: builds, object identity and the first run of every cell, one lock hold per command.
cd "$HOME/buster-fast-bench/5827-claude" || exit 1; mkdir -p out
run() { n="$1"; shift; scripts/lock.sh "$@" > "out/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
run build-base scripts/build.sh base && run build-head scripts/build.sh head || exit 1
run buildld-base scripts/buildld.sh base && run buildld-head scripts/buildld.sh head || exit 1
run objid-cc scripts/objid.sh buster-wf-cc; run objid-wf scripts/objid.sh buster-wf; run optid scripts/optid.sh
for p in 0 48 1040; do for c in sqlite shell lua raddbg radbin lnk musl; do run "paircc_${p}_$c" timeout -k 5 150 scripts/pair.sh cc $p $c; done; done
for p in 0 48 1040; do for c in sqlite lua musl; do run "pairopt_${p}_$c" timeout -k 5 150 scripts/pair.sh opt $p $c; done; done
echo done
