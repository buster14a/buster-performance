#!/bin/bash
# Summarize the retained procbench outputs using the original measurement tools.
set -euo pipefail
cd "$(dirname "$0")"
source_dir=${1:-raw/head}
tables=${2:-tables}
mkdir -p "$tables"
tools=$(mktemp -d)
trap 'rm -rf -- "$tools"' EXIT
cc -O2 medians.c -o "$tools/medians"
cc -O2 phasemedians.c -o "$tools/phasemedians"
shopt -s nullglob
for run_dir in "$source_dir"/primary-* "$source_dir"/fixed-* "$source_dir"/clocks-* "$source_dir"/printf "$source_dir"/page-policy "$source_dir"/arena-prefix; do
    run=${run_dir##*/}
    if [[ -s $run_dir/runs.tsv ]]; then
        "$tools/medians" "$run_dir/runs.tsv" > "$tables/$run.tsv"
    fi
    for label in ts-hello-static ts-hello-dyn ts-printf-static ts-printf-dyn ts-static-default ts-static-base ts-static-huge ts-static-head ts-static-control ts-static-bind ts-static-output ts-static-all; do
        captures=("$run_dir"/[0-9]*-"$label"-[0-9]*.0.err)
        if ((${#captures[@]})); then
            "$tools/phasemedians" "${captures[@]}" > "$tables/$run-$label.tsv"
            awk -F'\t' '
                FNR == 1 { total = 0; stages = 0 }
                $1 == "time-stage" && ($2 == "runtime" || $2 == "executable" || $2 == "write") {
                    total += $3;
                    stages++;
                    if (stages == 3) print total;
                }
            ' "${captures[@]}" | sort -n | awk -v run="$run" -v label="$label" '
                { values[NR] = $1 }
                END {
                    if (!NR) exit 1;
                    med = (values[int((NR + 1) / 2)] + values[int((NR + 2) / 2)]) / 2;
                    printf "%s\t%s\t%d\t%.3f\t%.3f\t%.3f\n", run, label, NR, med, values[1], values[NR];
                }
            '
        fi
    done
done
