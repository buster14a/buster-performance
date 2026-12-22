#!/bin/bash
D=$HOME/buster-fast-bench/5843-claude; cd $D
export EXCLUSIVE_OWNER=claude-5843 EXCLUSIVE_TITLE="buster-ld --incremental's slack (#5843)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5843
while ! grep -q "PREP DONE" prep.log; do sleep 2; done
hold() { ~/buster-fast-bench/exclusive.sh timeout -k 5 118 scripts/hold.sh "$@" || echo "FAILED $*"; }
hold grow hello_pie hello_static sqlite_o sqlite_g raddbg
hold grow synth_o synth_g
hold ab 1 hello_pie.1t:300 hello_pie.mt:300 hello_static.1t:300 hello_static.mt:300 sqlite_o.1t:200 sqlite_o.mt:200 sqlite_g.1t:200 sqlite_g.mt:200 raddbg.1t:200 raddbg.mt:200
hold ab 1 synth_o.1t:50 synth_o.mt:80 synth_g.1t:40 synth_g.mt:60
hold grow synthcpp_o synthcpp_g
hold ab 1 synthcpp_o.1t:60 synthcpp_o.mt:80 synthcpp_g.1t:24 synthcpp_g.mt:40
hold grow buster_self
hold ab 1 buster_self.1t:60 buster_self.mt:80
echo QUEUE DONE
