#!/bin/bash
D=$HOME/buster-fast-bench/5991-claude; cd $D; mkdir -p results/${OUT:-phases}
for i in ${INPUTS:-synth_o hello_static buster_self raddbg synthcpp_o}; do mkdir -p /dev/shm/5991-claude/$i
 for m in 1t mt; do n=12; case $i in hello*|raddbg) n=40;; esac; for r in $(seq $n); do for b in old base head6; do IFS=$'\t' read -r -a f < <(grep -P "^${b}_$m\t" lists/$i.h1.list); p=(); [ $m = 1t ] && p=(taskset -c 2)
  "${p[@]}" "${f[@]:3}" --time >> results/${OUT:-phases}/$i.$m.$b.time 2>&1; done; done; done; rm -rf /dev/shm/5991-claude/$i; done
