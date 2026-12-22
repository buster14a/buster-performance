#!/bin/bash
# run3.sh: the final head: every input, one lane and default lanes; the counters; and synth_o on default lanes twice more.
cd ~/buster-fast-bench/5987-claude
export EXCLUSIVE_OWNER=claude-5987 EXCLUSIVE_TITLE="Linker: FDEs that ld.lld -r orphans (#5987)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5998
X=~/buster-fast-bench/exclusive.sh; sha256sum bin/* > bin.sha256; rm -rf results
while read -r i m r p; do $X timeout -k 5 115 scripts/hold.sh $i $m $r $p > logs/3.$i.$m.log 2>&1; echo "$i $m $?"; sleep 2; done <<'Q'
synth_o 1t 300 4
synth_o mt 450 8
synthcpp_o 1t 300 4
synthcpp_o mt 450 8
buster_self 1t 300 4
buster_self mt 300 8
hello_static 1t 700 4
hello_static mt 700 8
Q
$X timeout -k 5 110 scripts/count.sh; echo "count $?"; mkdir -p final; mv results/* final/
for h in 2 3; do for i in synth_o synthcpp_o; do $X timeout -k 5 115 scripts/hold.sh $i mt 450 8 > logs/3.$i.$h.log 2>&1; echo "$i $h $?"; mkdir -p final$h; mv results/$i.mt.* final$h/; sleep 2; done; done
echo finished
