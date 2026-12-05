#!/bin/bash
# buster#3820 G1: the kernel profiles entry points with their childrens samples, direct against new.
cd ~/buster-fast-bench/3820-claude-g1/results/switch-probe
for v in direct new; do
    perf report -i kprof.$v.2.data --children --sort sym --stdio -g none 2> kprof.$v.children.err > kprof.$v.children.raw
    grep -F "[k]" kprof.$v.children.raw > kprof.$v.children.txt
done
