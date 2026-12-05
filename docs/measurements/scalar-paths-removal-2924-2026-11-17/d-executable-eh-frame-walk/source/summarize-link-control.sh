#!/usr/bin/env bash
set -euo pipefail

for path in "$@"; do
    printf '%s\n' "${path##*/}"
    awk '
        /^run [0-9]+ list 1 / {
            build = $5
            sub(/-again$/, "", build)
            print "wall_ms", build, $8
            for (i = 9; i < NF; i++) {
                if ($i == "user" && $(i+1) == "cycles,") print "user_cycles", build, $(i-1)
            }
        }
    ' "$path" | LC_ALL=C sort -k1,1 -k2,2 -k3,3n | awk '
        { rows[$1, $2, ++count[$1, $2]] = $3 }
        END {
            print "metric,base,head,head_vs_base_percent,observations_per_build"
            for (i = 1; i <= 2; i++) {
                metric = i == 1 ? "wall_ms" : "user_cycles"
                n = count[metric, "base"]
                if (n == 0 || count[metric, "head"] != n) exit 1
                left = int((n+1)/2)
                right = int((n+2)/2)
                base = (rows[metric, "base", left] + rows[metric, "base", right])/2
                head = (rows[metric, "head", left] + rows[metric, "head", right])/2
                printf "%s,%.6f,%.6f,%+.3f,%d\n", metric, base, head, 100*(head/base-1), n
            }
        }
    '
done
