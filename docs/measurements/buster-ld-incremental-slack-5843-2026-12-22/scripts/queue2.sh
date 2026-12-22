#!/bin/bash
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
hold() { ~/buster-fast-bench/exclusive.sh timeout -k 5 118 scripts/hold.sh "$@" || echo "FAILED $*"; }
for t in 2 3; do
  hold ab $t synth_o.mt:200 synth_g.mt:150
  hold ab $t synthcpp_o.mt:200 synthcpp_g.mt:90
done
hold grow buster_self
hold ab 2 buster_self.1t:200 buster_self.mt:300
echo QUEUE2 DONE
