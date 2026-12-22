#!/bin/bash
# swap.sh: pie_o on one lane, base and head (placement 0), each writing each of two output files made in either order; then the counters.
cd $HOME/buster-fast-bench/5845-claude; O=/dev/shm/5845-claude; mkdir -p $O
: > lists/swap.list
for b in base head; do for o in x y; do grep "^$b-0	" lists/pie_o_1t.list | sed "s#^$b-0	#$b-$o	#; s#$O/pie_o-$b.out#$O/swap-$o.out#" >> lists/swap.list; done; done
for order in "x y" "y x"; do rm -f $O/swap-*.out
  for o in $order; do IFS=$'\t' read -r -a f < <(grep "^base-$o	" lists/swap.list); "${f[@]:3}"; done
  echo "== files made in the order $order"; bin/linkbench lists/swap.list 3 500 1 25 warm 5845 2>&1 >/dev/null | grep median; done
for r in 1 2; do for c in base-x head-x; do IFS=$'\t' read -r -a f < <(grep "^$c	" lists/swap.list)
  perf stat -r 60 -e instructions:u,cycles:u,instructions:k,cycles:k,page-faults,L1-dcache-load-misses:u taskset -c 2 "${f[@]:3}" 2>&1 | awk -v b=$c '/:u|:k|faults/{printf "%s %s  ", $1, $2} END{print b}'; done; done
rm -rf $O
