#!/usr/bin/env bash
# queue4.sh: the measurement on current main (base) and the pull request merged with it (head): builds, object identity, then
# every buster-wf-cc, buster-wf-opt and buster-ld cell, one lock hold per command. Results in out2/ and ld2/.
cd "$HOME/buster-fast-bench/5827-claude" || exit 1; mkdir -p out2 ld2 log2; export RUN=2
run() { n="$1"; shift; scripts/lock.sh "$@" > "log2/$n.log" 2>&1; s=$?; echo "$(date -u +%T) $n exit $s"; return $s; }
run build-base scripts/build.sh base && run build-head scripts/build.sh head || exit 1
run buildld-base scripts/buildld.sh base && run buildld-head scripts/buildld.sh head || exit 1
run objid-cc scripts/objid.sh buster-wf-cc; run objid-wf scripts/objid.sh buster-wf; run optid scripts/optid.sh
for i in hello sqlite synth raddbg; do for l in 1 4 8 0; do run "ld_${i}_$l" timeout -k 5 110 scripts/ldbench.py $i $l 61 "ld2/${i}_$l.tsv"; done; done
for p in 0 48 1040; do for c in sqlite shell lua raddbg radbin lnk musl; do run "paircc_${p}_$c" timeout -k 5 150 scripts/pair.sh cc $p $c; done; done
for p in 0 48 1040; do for c in sqlite lua musl; do run "pairopt_${p}_$c" timeout -k 5 150 scripts/pair.sh opt $p $c; done; done
echo done
