#!/usr/bin/env bash
# container side: vcold.sh BASE "VARIANTS" "CORPORA" [REPS]: cold pairs of each variant against BASE, two variants a lock hold; one row a variant.
cd /home/user/buster/build/ceiling || exit 1; b=$1; V=($2); C="$3"; R=${4:-11}
for ((i=0;i<${#V[@]};i+=2)); do bench/bp.sh "for v in ${V[*]:i:2}; do BASE=$b TAG=_$b timeout 60 scripts/pair.sh \$v 4 $R $C >/dev/null; done" >/dev/null 2>&1; done
timeout 60 tailscale ssh david@benchpress "cd ~/buster-fast-bench/4961-ceiling-claude/out && tar czf - $(for v in "${V[@]}"; do printf 'pair_%s_*_%s.raw ' "$v" "$b"; done)" | tar xzf - -C out/bcold
for v in "${V[@]}"; do python3 bench/rawsum.py $(for c in $C; do echo out/bcold/pair_${v}_${c}_$b.raw; done) | awk -v v="$v" -v C="$C" 'BEGIN{split(C,c," ")} {r=""; for(i=1;i<=NF;i++) if ($i ~ /^\(x/) r=substr($i,3,6); printf "%s %s  ", c[NR], r; s+=r; n++} END{printf " mean %.4f <- %s\n", s/n, v}'; done
