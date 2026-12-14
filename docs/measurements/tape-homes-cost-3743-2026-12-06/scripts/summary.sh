#!/bin/bash
# summary.sh RUNS.tsv: for each unit and tree, the mean over its placements of each placement's median, with the least
# and the most, and each tree against the first named (the trees in builds.txt's order, beside RUNS.tsv, where it is).
order=$(dirname "$1")/builds.txt
[ -f "$order" ] || order=/dev/null
awk -F"\t" -v order="$order" '
FILENAME == order { split($1, tb, "@"); if (!(tb[1] in seen)) { seen[tb[1]] = 1; trees[++nt] = tb[1] }; next }
{
    split($3, tb, "@"); t = tb[1]; s = tb[2]
    if (!(t in seen)) { seen[t] = 1; trees[++nt] = t }
    if (!(($2) in useen)) { useen[$2] = 1; units[++nu] = $2 }
    if (!((t SUBSEP s) in sseen)) { sseen[t, s] = 1; shifts[t] = shifts[t] " " s }
    n = split($4, kv, " ")
    for (i = 1; i <= n; i += 1) { split(kv[i], p, "="); key = $2 SUBSEP t SUBSEP s SUBSEP p[1]; c = ++count[key]; val[key, c] = p[2] + 0 }
}
function median(key,   n, i, j, a, tmp)
{
    n = count[key]
    for (i = 1; i <= n; i += 1) a[i] = val[key, i]
    for (i = 2; i <= n; i += 1) { tmp = a[i]; for (j = i - 1; j >= 1 && a[j] > tmp; j -= 1) a[j + 1] = a[j]; a[j + 1] = tmp }
    return n % 2 ? a[(n + 1) / 2] : (a[n / 2] + a[n / 2 + 1]) / 2
}
function stat(u, t, e,   m, ns, sh, i, sum, lo, hi)
{
    ns = split(shifts[t], sh, " "); sum = 0; lo = 1e300; hi = -1e300
    for (i = 1; i <= ns; i += 1) { m = median(u SUBSEP t SUBSEP sh[i] SUBSEP e); sum += m; if (m < lo) lo = m; if (m > hi) hi = m }
    S_mean = sum / ns; S_lo = lo; S_hi = hi; S_n = ns
}
END {
    printf "%-8s %-12s %26s %28s %9s %10s %8s %8s\n", "unit", "tree", "ms: mean (least-most)", "user Mcyc: mean (least-most)", "kern Mcyc", "instr M", "miss K", "faults"
    for (ui = 1; ui <= nu; ui += 1) {
        u = units[ui]
        stat(u, trees[1], "task-clock"); bms = S_mean; stat(u, trees[1], "cycles:u"); bcu = S_mean; stat(u, trees[1], "instructions:u"); bin = S_mean
        for (ti = 1; ti <= nt; ti += 1) {
            t = trees[ti]
            stat(u, t, "task-clock"); ms = S_mean; mlo = S_lo; mhi = S_hi; np = S_n
            stat(u, t, "cycles:u"); cu = S_mean; clo = S_lo; chi = S_hi
            stat(u, t, "cycles:k"); ck = S_mean
            stat(u, t, "instructions:u"); ins = S_mean
            stat(u, t, "branch-misses:u"); mis = S_mean
            stat(u, t, "page-faults"); pf = S_mean
            printf "%-8s %-12s %8.3f (%7.3f-%7.3f) %9.3f (%7.3f-%7.3f) %9.3f %10.3f %8.1f %8.0f  ms %+6.2f%%  cycles %+6.2f%%  instr %+6.2f%%  [%d]\n", u, t, ms, mlo, mhi, cu / 1e6, clo / 1e6, chi / 1e6, ck / 1e6, ins / 1e6, mis / 1e3, pf, 100 * (ms / bms - 1), 100 * (cu / bcu - 1), 100 * (ins / bin - 1), np
        }
    }
}' "$order" "$1"
