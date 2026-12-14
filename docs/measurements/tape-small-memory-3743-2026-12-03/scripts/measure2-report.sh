#!/usr/bin/env bash
# measure2-report.sh A B OUT: per set, each placement's B/A of user+kernel cycles and of elapsed time (the means of each
# build's two runs), then their mean, smallest and largest over the placements, and each build's elapsed time a
# compile (the mean over all its runs).
cd ~/buster-fast-bench/tape-claude-ky3spc
A=$1; B=$2; OUT=$3
for s in empty musl lua rad sqlite; do
  for p in 0 528 1056 1584 2112 2640 3168 3696; do
    for b in $A $B; do
      for r in 1 2; do
        t=$(grep -h '^elapsed_ns' $OUT/$s-$p-$b.$r.time | awk '{print $2}')
        grep -v '^#' $OUT/$s-$p-$b.$r.stat | awk -F, -v s=$s -v p=$p -v b=$b -v r=$r -v t=$t 'NF > 3 {v[$3]=$1} END {printf "%s %s %s %s %d %d %d %d\n", s, p, b, r, v["cycles:u"], v["cycles:k"], v["instructions:u"], t}'
      done
    done
  done
done > $OUT/rows.txt
awk -v A=$A -v B=$B -v compiles="empty=300 musl=1002 lua=102 rad=10 sqlite=20" '
BEGIN { n = split(compiles, pairs, " "); for (i = 1; i <= n; i++) { split(pairs[i], kv, "="); per[kv[1]] = kv[2] } }
{ key = $1 " " $2; u[key, $3] += $5 / 2; k[key, $3] += $6 / 2; ins[key, $3] += $7 / 2; t[key, $3] += $8 / 2; sets[$1] = 1; keys[key] = $1 }
END {
  for (s in sets) {
    n = 0; su = sk = ss = st = 0; mins = 9; maxs = -9; mint = 9; maxt = -9; ta = tb = ia = ib = 0
    for (key in keys) if (keys[key] == s) {
      rs = (u[key, B] + k[key, B]) / (u[key, A] + k[key, A]) - 1; rt = t[key, B] / t[key, A] - 1
      ss += rs; st += rt; su += u[key, B] / u[key, A] - 1; sk += k[key, B] / k[key, A] - 1; n += 1
      if (rs < mins) mins = rs; if (rs > maxs) maxs = rs; if (rt < mint) mint = rt; if (rt > maxt) maxt = rt
      ta += t[key, A]; tb += t[key, B]; ia += ins[key, A]; ib += ins[key, B]
    }
    printf "%-7s placements %d: user+kernel %+.2f%% (%+.2f%% to %+.2f%%), user %+.2f%%, kernel %+.2f%%, elapsed %+.2f%% (%+.2f%% to %+.2f%%), instructions %+.3f%%; a compile %.1f us and %.1f us\n", s, n, 100 * ss / n, 100 * mins, 100 * maxs, 100 * su / n, 100 * sk / n, 100 * st / n, 100 * mint, 100 * maxt, 100 * (ib / ia - 1), ta / n / per[s] / 1000, tb / n / per[s] / 1000
  }
}' $OUT/rows.txt
