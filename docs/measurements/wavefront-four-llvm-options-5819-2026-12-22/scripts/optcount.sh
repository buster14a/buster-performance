#!/usr/bin/env bash
# optcount.sh CORPUS: user instructions, cycles and branch misses of cold buster-wf-opt runs, base and head interleaved, 9 rounds; medians.
. "$HOME/buster-fast-bench/5819-claude/scripts/corp.sh"; c="$1"; args_for "$c" "$T/oc.o"
if [ "$c" != sqlite ]; then A=(); for a in "${ARGS[@]}"; do case "$a" in *.c|-c) ;; *) A+=("$a");; esac; done; mapfile -t F < "$ROOT/out/opt_ok_$c.list"; ARGS=("${A[@]}" -c "${F[@]}"); else ARGS=("${ARGS[@]:1}"); fi
cd "$RUNDIR"; for r in $(seq 9); do for v in base head; do taskset -c 2 perf stat -x, -e instructions:u,cycles:u,branch-misses:u -- "$ROOT/bin-$v/buster-wf-opt" --wf-opt -O2 "${ARGS[@]}" 2>&1 >/dev/null | awk -F, -v v=$v '/:[uk]/{print v,$3,$1}'; done; done |
  sort -k1,2 -k3n | awk '{k=$1" "$2; a[k]=a[k]" "$3} END{for(k in a){n=split(a[k],x," "); print k, x[int((n+1)/2)]}}' | sort -k2,2 -k1,1 | awk -v c=$c '{if($1=="base")b=$3; else printf "%s %-16s base %11d head %11d ratio %.4f\n",c,$2,b,$3,$3/b}'
