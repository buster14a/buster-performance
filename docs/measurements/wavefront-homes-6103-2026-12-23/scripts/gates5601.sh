#!/bin/bash
# gates5601.sh OUT ARM...: #5601's gates on sqlite3.c with wf_opt_b1_test: --fe-only, --skip-finalize and all of B1, the arms in turn, four placements
W=$(cd "$(dirname "$0")" && pwd); cd $W || exit 1; o=$1; shift; mkdir -p raw/$o; C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; Q=$C/sqlite/sqlite3.c
F=(-w -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
E1="cycles:u,instructions:u,branches:u,branch-misses:u"; E2="cycles:k,L1-icache-load-misses:u,op_cache_hit_miss.op_cache_miss:u"
{ date -u +%FT%TZ; cat /proc/loadavg; uname -r; sha256sum bin/b1-*; } > raw/$o/env.txt
for a in "$@"; do taskset -c 2 bin/b1-$a-0 --file $Q --no-verify "${F[@]}" > raw/$o/warm_$a.txt; done
for r in 1 2 3; do for pad in 0 528 1056 1584; do for mode in fe_only skip_fin full; do
  case $mode in fe_only) m=(--fe-only);; skip_fin) m=(--skip-finalize --no-verify);; full) m=(--no-verify);; esac
  for pass in 1 2; do case $pass in 1) ev=$E1;; 2) ev=$E2;; esac
    if [ $((r % 2)) = 1 ]; then L=("$@"); else L=(); for a in "$@"; do L=("$a" "${L[@]}"); done; fi
    for a in "${L[@]}"; do taskset -c 2 perf stat -j -r 5 -e "$ev" -o raw/$o/${a}_${mode}_p${pad}_pass${pass}_r$r.json -- bin/b1-$a-$pad --file $Q "${m[@]}" "${F[@]}" > /dev/null; done
  done; done; done; done
cat /proc/loadavg >> raw/$o/env.txt
