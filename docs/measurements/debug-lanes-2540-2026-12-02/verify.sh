#!/usr/bin/env bash
set -euo pipefail
outputs=${1:?pass the output directory from the benchmark}
for placement in one default; do
    for workload in shell object; do
        for mode in plain debug; do
            prefix=$placement-$workload-$mode
            cmp "$outputs/$prefix-before" "$outputs/$prefix-merged"
            sha256sum "$outputs/$prefix-before" "$outputs/$prefix-merged"
        done
    done
    for variant in before merged main; do
        for mode in plain debug; do
            program=$outputs/$placement-shell-$mode-$variant
            result=$(taskset -c 2 "$program" :memory: 'select 6*7, sqlite_version(), sqrt(2.0);')
            [[ $result == '42|3.53.2|1.4142135623730952' ]]
            printf '%s %s %s %s\n' "$placement" "$variant" "$mode" "$result"
        done
    done
done
