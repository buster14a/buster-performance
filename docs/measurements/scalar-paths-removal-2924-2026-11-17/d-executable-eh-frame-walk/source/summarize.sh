#!/usr/bin/env bash
set -euo pipefail

awk -F, '
    FNR == 1 { next }
    {
        key = $1 "," $2 "," $3
        values[key, ++count[key]] = $6
        if ($6 <= 1) wins[key]++
        if ($6 > max[key]) max[key] = $6
    }
    END {
        print "shape,entries,fdes,median_ratio,worst_ratio,runs_at_parity,complete_runs"
        for (key in count) {
            if (count[key] == 3) {
                a = values[key, 1]
                b = values[key, 2]
                c = values[key, 3]
                if (a > b) { swap = a; a = b; b = swap }
                if (b > c) { swap = b; b = c; c = swap }
                median = a > b ? a : b
                printf "%s,%.5f,%.5f,%d,%d\n", key, median, max[key], wins[key], count[key]
            }
        }
    }
' "$@"
