#!/bin/bash
set -euo pipefail
raw=${1:?capture directory}
printf 'fixture\tkind\tversion\tstage\truns\tmedian_ms\tmin_ms\tmax_ms\n'
for fixture in puts printf; do
    for kind in static dynamic static-pie; do
        for version in base head; do
            for stage in runtime executable write link emit-setup; do
                awk -F'\t' -v stage="$stage" '
                    FNR == 1 { sum = 0; phases = 0 }
                    $1 == "time-stage" && $2 == stage { print $3 }
                    stage == "link" && $1 == "time-stage" && ($2 == "runtime" || $2 == "executable" || $2 == "write") {
                        sum += $3;
                        if (++phases == 3) print sum;
                    }
                ' "$raw"/*-ts-"$fixture-$kind-$version"-*.0.err | sort -n | awk -v fixture="$fixture" -v kind="$kind" -v version="$version" -v stage="$stage" '
                    { values[NR] = $1 }
                    END {
                        if (NR != 48) exit 1;
                        med = (values[int((NR + 1) / 2)] + values[int((NR + 2) / 2)]) / 2;
                        printf "%s\t%s\t%s\t%s\t%d\t%.4f\t%.4f\t%.4f\n", fixture, kind, version, stage, NR, med, values[1], values[NR];
                    }
                '
            done
        done
    done
done
