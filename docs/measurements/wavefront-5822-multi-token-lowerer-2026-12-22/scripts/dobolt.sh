#!/usr/bin/env bash
# container side: dobolt.sh BUILD OUT "CORPORA_CC" "CORPORA_WF" [BOLT FLAGS...]: BOLT both drivers of BUILD with the summed profiles of the corpora; result in bolt/bin-OUT.
cd /home/user/buster/build/ceiling/bolt || exit 1; B=/usr/lib/llvm-23/bin; b=$1 o=$2 cc=$3 wf=$4; shift 4; mkdir -p "bin-$o"
F=("$@"); [ ${#F[@]} = 0 ] && F=(-reorder-blocks=ext-tsp -reorder-functions=cdsort -split-functions -split-all-cold -icf=all)
one() { # KIND BINARY CORPORA
  for c in $3; do cat "out/lbr/${b}_${c}_$1.agg"; done > "tmp_${o}_$1.agg"
  $B/perf2bolt --strict=0 -pa -p "tmp_${o}_$1.agg" -o "tmp_${o}_$1.fdata" "bin-$b/$2" > "tmp_${o}_$1.p2b" 2>&1 || echo "perf2bolt failed $o $1"
  $B/llvm-bolt "bin-$b/$2" -o "bin-$o/$2" -data="tmp_${o}_$1.fdata" "${F[@]}" -dyno-stats > "tmp_${o}_$1.log" 2>&1 || echo "bolt failed $o $1"
  printf '%s %s: %s; %s\n' "$o" "$2" "$(grep -m1 'splitting separates' "tmp_${o}_$1.log" | sed 's/BOLT-INFO: //')" "$(grep ' taken branches' "tmp_${o}_$1.log" | tail -1 | xargs)"
  rm -f "tmp_${o}_$1.agg" "tmp_${o}_$1.fdata"; }
one cc buster-wf-cc "$cc" & one wf buster-wf "$wf" & wait
