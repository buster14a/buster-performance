#!/usr/bin/env bash
# container side: stalebolt.sh BUILD OLDBUILD OUT "CORPORA" [FLAGS]: lay out BUILD's shipped driver with a profile taken from OLDBUILD's, blocks matched by hash.
cd /home/user/buster/build/ceiling/bolt || exit 1; B=/usr/lib/llvm-23/bin; b=$1 old=$2 o=$3 cc=$4; shift 4; mkdir -p "bin-$o"
for c in $cc; do cat "out/lbr/${old}_${c}_cc.agg"; done > "st_$o.agg"
$B/perf2bolt --strict=0 -pa -p "st_$o.agg" -o "st_$o.yaml" -profile-format=yaml "bin-$old/buster-wf-cc" > "st_$o.p2b" 2>&1 || echo "perf2bolt failed $o"
$B/llvm-bolt "bin-$b/buster-wf-cc" -o "bin-$o/buster-wf-cc" -data="st_$o.yaml" -infer-stale-profile -no-huge-pages -reorder-blocks=ext-tsp -reorder-functions=cdsort -split-functions -split-all-cold -icf=all -dyno-stats "$@" > "st_$o.log" 2>&1 || echo "bolt failed $o: $(grep -m1 ERROR "st_$o.log")"
echo "$o: yaml $(stat -c %s "st_$o.yaml") bytes, xz $(xz -9e -c "st_$o.yaml" | wc -c); $(grep -iE "stale|inferred|matched" "st_$o.log" | sed 's/BOLT-INFO: //' | tr '\n' ';' | cut -c1-420); $(grep ' taken branches' "st_$o.log" | tail -1 | xargs)"
