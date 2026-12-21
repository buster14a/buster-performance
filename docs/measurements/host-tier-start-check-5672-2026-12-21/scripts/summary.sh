#!/bin/bash
# usage: summary.sh DIR   medians over the rounds of DIR/start-p*.txt: user cycles (M) and their ratio to base's,
# kernel cycles, page faults and user instructions, by unit, placement and arm.
set -euo pipefail
for p in 0 16 1040; do
    grep '^round=' "$1/start-p$p.txt" | sed -e 's/[a-z:-]*=//g' -e 's/M / /g' | awk -v p=$p '{ print $2, p, $3, $4, $5, $6, $7 }'
done | sort -k1,1 -k2,2n -k3,3 -k4,4n | awk '
function flush(   mid, u, k) {
    if (n == 0) return
    mid = int((n + 1) / 2)
    u = (n % 2) ? us[mid] : (us[mid] + us[mid + 1]) / 2
    for (i = 1; i <= n; i++) for (j = i + 1; j <= n; j++) if (ks[j] < ks[i]) { t = ks[i]; ks[i] = ks[j]; ks[j] = t }
    k = (n % 2) ? ks[mid] : (ks[mid] + ks[mid + 1]) / 2
    med[key] = u; kern[key] = k; lo[key] = us[1]; hi[key] = us[n]; flt[key] = f; ins[key] = in_; cnt[key] = n; order[++keys] = key
    n = 0
}
{ k2 = $1 " " $2 " " $3; if (k2 != key) { flush(); key = k2 } n++; us[n] = $4; ks[n] = $5; f = $6; in_ = $7 }
END {
    flush()
    for (i = 1; i <= keys; i++) {
        split(order[i], part, " ")
        b = med[part[1] " " part[2] " base"]
        printf "%-6s p%-5s %-7s user %.4f (%.4f to %.4f, n=%d) to base %.4f | kernel %.4f | faults %d | user instructions %.4f\n", part[1], part[2], part[3], med[order[i]], lo[order[i]], hi[order[i]], cnt[order[i]], med[order[i]] / b, kern[order[i]], flt[order[i]], ins[order[i]]
    }
}'
