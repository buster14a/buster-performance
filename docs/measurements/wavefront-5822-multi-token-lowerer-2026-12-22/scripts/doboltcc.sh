#!/usr/bin/env bash
# container side: doboltcc.sh BUILD OUT "CORPORA" FLAGS...: BOLT only the shipped driver of BUILD.
cd /home/user/buster/build/ceiling/bolt || exit 1; B=/usr/lib/llvm-23/bin; b=$1 o=$2 cc=$3; shift 3; mkdir -p "bin-$o"
for c in $cc; do cat "out/lbr/${b}_${c}_cc.agg"; done > "tmp_$o.agg"
$B/perf2bolt --strict=0 -pa -p "tmp_$o.agg" -o "tmp_$o.fdata" "bin-$b/buster-wf-cc" > "tmp_$o.p2b" 2>&1 || echo "perf2bolt failed $o"
$B/llvm-bolt "bin-$b/buster-wf-cc" -o "bin-$o/buster-wf-cc" -data="tmp_$o.fdata" "$@" -dyno-stats > "tmp_$o.log" 2>&1 || echo "bolt failed $o: $(grep -m1 ERROR "tmp_$o.log")"
printf '%-6s size %s; %s\n' "$o" "$(stat -c %s "bin-$o/buster-wf-cc")" "$(grep ' taken branches' "tmp_$o.log" | tail -1 | xargs)"
rm -f "tmp_$o.agg" "tmp_$o.fdata"
