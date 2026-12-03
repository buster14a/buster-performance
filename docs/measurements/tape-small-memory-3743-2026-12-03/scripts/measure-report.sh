#!/usr/bin/env bash
# measure-report.sh A B OUT: per set, each placement's B/A of user+kernel cycles (the means of each build's two runs),
# then their mean, smallest and largest over the placements; the same for user cycles, kernel cycles and wall time.
cd ~/buster-fast-bench/tape-claude-ky3spc
A=$1; B=$2; OUT=$3
for s in empty musl lua rad sqlite; do
  for p in 0 528 1056 1584 2112 2640 3168 3696; do
    for b in $A $B; do
      for r in 1 2; do
        grep -v '^#' $OUT/$s-$p-$b.$r.stat | awk -F, -v s=$s -v p=$p -v b=$b -v r=$r 'NF > 3 {v[$3]=$1} END {printf "%s %s %s %s %d %d %d %d\n", s, p, b, r, v["cycles:u"], v["cycles:k"], v["instructions:u"], v["duration_time"]}'
      done
    done
  done
done > $OUT/rows.txt
awk -v A=$A -v B=$B '
{ key = $1 " " $2; u[key, $3] += $5 / 2; k[key, $3] += $6 / 2; ins[key, $3] += $7 / 2; t[key, $3] += $8 / 2; sets[$1] = 1; keys[key] = $1 }
END {
  for (s in sets) {
    n = 0; su = sk = ss = st = 0; mins = 9; maxs = -9; ua = ub = ka = kb = ia = ib = 0
    for (key in keys) if (keys[key] == s) {
      rs = (u[key, B] + k[key, B]) / (u[key, A] + k[key, A]) - 1
      ss += rs; su += u[key, B] / u[key, A] - 1; sk += k[key, B] / k[key, A] - 1; n += 1
      if (rs < mins) mins = rs; if (rs > maxs) maxs = rs
      ua += u[key, A]; ub += u[key, B]; ka += k[key, A]; kb += k[key, B]; ia += ins[key, A]; ib += ins[key, B]
    }
    printf "%-7s placements %d: user+kernel %+.2f%% (%+.2f%% to %+.2f%%), user %+.2f%%, kernel %+.2f%%, instructions %+.3f%%; A u=%.0f k=%.0f, B u=%.0f k=%.0f (means a run)\n", s, n, 100 * ss / n, 100 * mins, 100 * maxs, 100 * su / n, 100 * sk / n, 100 * (ib / ia - 1), ua / n, ka / n, ub / n, kb / n
  }
}' $OUT/rows.txt
