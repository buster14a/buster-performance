# median of each (name, event); prints one row a name
BEGIN { FS = OFS = "\t" }
{ if ($4 + 0 < 99.9 && $4 != "") bad++; v[$1, $2, ++c[$1, $2]] = $3; if (!($1 in seen)) { seen[$1] = 1; order[++n] = $1 } }
function median(a, e,   k, i, j, t, w) { k = c[a, e]; if (!k) return 0; for (i = 1; i <= k; i++) w[i] = v[a, e, i] + 0; for (i = 2; i <= k; i++) { t = w[i]; for (j = i - 1; j > 0 && w[j] > t; j--) w[j + 1] = w[j]; w[j + 1] = t } return k % 2 ? w[(k + 1) / 2] : (w[k / 2] + w[k / 2 + 1]) / 2 }
END {
  printf "%-12s %9s %9s %9s %9s %9s %8s %8s %7s\n", "", "ms", "Mcyc:u", "Mcyc:k", "Mcyc", "Minsn:u", "Kbmiss", "Kl1i", "faults"
  for (i = 1; i <= n; i++) { a = order[i]; printf "%-12s %9.3f %9.2f %9.2f %9.2f %9.2f %8.1f %8.1f %7d\n", a, median(a, "duration_time") / 1e6, median(a, "cycles:u") / 1e6, median(a, "cycles:k") / 1e6, (median(a, "cycles:u") + median(a, "cycles:k")) / 1e6, median(a, "instructions:u") / 1e6, median(a, "branch-misses:u") / 1e3, median(a, "L1-icache-load-misses:u") / 1e3, median(a, "page-faults") }
  if (bad) print bad " counts were multiplexed"
}
