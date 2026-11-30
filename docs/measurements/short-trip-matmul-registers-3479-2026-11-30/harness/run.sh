#!/bin/bash
# #3479: the short-call harness at four matched entry residues, both targets, one locked run per image (images by
# build.py: t-TARGET from scalar, main, cand and cscalar objects; verify mode on bench-0).
# Usage: ./run.sh TAG [ROUNDS]   (images in t-TARGET/, results in results/TAG/)
set -euo pipefail
cd "$(dirname "$0")"
tag=$1
rounds=${2:-6}
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: matmul_f32 short calls (registers)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results/$tag
for arch in znver5 x86-64; do
 ./t-$arch/bench-0 verify 1 > results/$tag/verify-$arch.txt
 awk '{k=$3" "$4; if(!(k in d)) d[k]=$7; else if(d[k]!=$7) bad++} END{exit bad+0}' results/$tag/verify-$arch.txt
 for pad in 0 16 32 48; do
  out=results/$tag/$arch-$pad.txt
  "$HOME/buster-fast-bench/exclusive.sh" timeout 400 taskset -c 2 ./t-$arch/bench-$pad $pad $rounds > $out.tmp 2> results/$tag/$arch-$pad.err
  awk '{k=$3" "$4; if(!(k in d)) d[k]=$7; else if(d[k]!=$7) bad++} END{exit bad+0}' $out.tmp
  mv $out.tmp $out
  sleep 20
 done
done
echo done > results/$tag/DONE
