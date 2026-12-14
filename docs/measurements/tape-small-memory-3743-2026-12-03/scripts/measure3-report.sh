#!/usr/bin/env bash
# measure3-report.sh OUT BASE BUILD...: each build against BASE: the mean over placements of the placement's ratio
# (the means of each build's two runs), its smallest and largest, for user+kernel, user and kernel cycles; and the
# medians over all runs of each build's user and kernel cycles a run.
cd ~/buster-fast-bench/tape-claude-ky3spc
OUT=$1; BASE=$2; shift 2
for b in "$@"; do
  awk -v A=$BASE -v B=$b '
  { u[$1, $2] += $4 / 2; k[$1, $2] += $5 / 2; ps[$1] = 1 }
  END {
    n = 0; ss = su = sk = 0; mn = 9; mx = -9
    for (p in ps) { r = (u[p, B] + k[p, B]) / (u[p, A] + k[p, A]) - 1; ss += r; su += u[p, B] / u[p, A] - 1; sk += k[p, B] / k[p, A] - 1; n += 1; if (r < mn) mn = r; if (r > mx) mx = r }
    printf "%s against %s, %d placements: user+kernel %+.2f%% (%+.2f%% to %+.2f%%), user %+.2f%%, kernel %+.2f%%\n", B, A, n, 100 * ss / n, 100 * mn, 100 * mx, 100 * su / n, 100 * sk / n
  }' $OUT/rows.txt
done
for b in $BASE "$@"; do
  printf "%s medians a run: user %s, kernel %s\n" $b "$(awk -v b=$b '$2 == b {print $4}' $OUT/rows.txt | sort -n | awk '{a[NR]=$1} END {print (a[int((NR+1)/2)] + a[int(NR/2)+1]) / 2}')" "$(awk -v b=$b '$2 == b {print $5}' $OUT/rows.txt | sort -n | awk '{a[NR]=$1} END {print (a[int((NR+1)/2)] + a[int(NR/2)+1]) / 2}')"
done
