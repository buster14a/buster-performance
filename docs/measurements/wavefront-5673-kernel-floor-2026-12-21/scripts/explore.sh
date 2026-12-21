#!/usr/bin/env bash
# Exploratory kernel profile of one corpus: folded kernel chains, most samples first.
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1; R=$2
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"; args_for "$C"; cd "$RUNDIR"
"$W/bin/buster-wf-cc" "${ARGS[@]}"
export CCBIN="$W/bin/buster-wf-cc" R
perf record -q -e cycles -c 100003 --kernel-callchains -g -o /dev/shm/5673/explore.data -- taskset -c 2 bash -c 'for ((i=0;i<R;i++)); do "$CCBIN" "$@" || exit 1; done' _ "${ARGS[@]}"
perf script -i /dev/shm/5673/explore.data -F comm,ip,sym --comm buster-wf-cc 2>/dev/null | awk '
/^$/ { if (n) { s=""; for (i=n;i>=1;i--) s = s (i<n?";":"") f[i]; c[s]++ } n=0; next }
/^\t/ || /^ +[0-9a-f]+ / { if ($1 ~ /^ffffffff/) { n++; f[n]=$2 } else if (n==0) { n=1; f[1]="[user]"; } next }
{ n=0 }
END { for (s in c) print c[s] "\t" s }' | sort -rn > "$W/res_explore_$C.txt"
wc -l "$W/res_explore_$C.txt"; awk '{t+=$1} END{print "samples",t}' "$W/res_explore_$C.txt"
perf report -i /dev/shm/5673/explore.data --stats 2>/dev/null | grep -i -E "throttle|lost|SAMPLE" | head
