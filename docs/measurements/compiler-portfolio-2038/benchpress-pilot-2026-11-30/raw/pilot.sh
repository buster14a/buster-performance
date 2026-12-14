#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
portfolio=$root/docs/measurements/compiler-portfolio-2038/v1/portfolio.sh

if [[ ${1-} == in-lock ]]; then
    mode=$2
    case_id=$3
    cpus=$4
    receipt=$5
    result=$6
    start=$(date +%s%N)
    cp /var/lib/buster-9700x/owner "$receipt/acquired.txt"
    rc=0
    if [[ "$mode" == memory ]]; then
        systemd-run --user --quiet --wait --pipe --collect \
            --property=Delegate=memory --property=DelegateSubgroup=supervisor --property=RuntimeMaxSec=190s \
            bash "$root/pilot.sh" measure-memory "$case_id" "$cpus" "$result" || rc=$?
    else
        PORTFOLIO_PMU=$([[ "$mode" == pmu ]] && printf 1 || printf 0) \
            "$portfolio" run "$case_id" "$root/prepared" "$root/buster/build/compiler" "$cpus" "$result" || rc=$?
    fi
    printf '%s\t%s\t%s\n' "$start" "$(date +%s%N)" "$rc" > "$receipt/in-lock.tsv"
    exit "$rc"
fi

export PATH="$(cat "$root/clang.path")"
export PORTFOLIO_SOURCE="$(cat "$root/buster.commit")"
export PORTFOLIO_BUILD_CONFIG="$(cat "$root/build-config.sha256")"
if [[ ${1-} == measure-memory ]]; then
    subgroup=$(awk -F : '$1 == 0 {print $3}' /proc/self/cgroup)
    [[ "$subgroup" == */supervisor && "$subgroup" == */run-*.service/supervisor ]]
    export PORTFOLIO_CGROUP=/sys/fs/cgroup${subgroup%/supervisor}
    printf '+memory\n' > "$PORTFOLIO_CGROUP/cgroup.subtree_control"
    exec "$portfolio" run "$2" "$root/prepared" "$root/buster/build/compiler" "$3" "$4"
fi

lock=$HOME/buster-fast-bench/exclusive.sh
pace=${1:?nightly, targeted, pmu or memory}
receipt_root=$root/$pace
scratch=$(mktemp -d /tmp/buster-portfolio-2038.XXXXXXXX)
printf '%s\n' "$scratch" > "$receipt_root.results"
mkdir "$receipt_root"
export EXCLUSIVE_OWNER=2038-codex
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2038
# CPU 2's SMT sibling is offline. Other physical cores use the first thread.
core_order=(2 0 1 3 4 5 6 7)
failed=0
measure()
{
    local case_id=$1 count=$2 cpus block receipt before rc=0
    cpus=$(IFS=,; printf %s "${core_order[*]:0:count}")
    block=$case_id-$count
    receipt=$receipt_root/$block
    mkdir "$receipt"
    printf '%s\t%s\t%s\n' "$case_id" "$count" "$cpus" > "$receipt/selection.tsv"
    export EXCLUSIVE_TITLE="Compiler portfolio v1 $pace $case_id on $count cores"
    before=$(date +%s%N)
    "$lock" bash "$root/pilot.sh" in-lock "$pace" "$case_id" "$cpus" "$receipt" "$scratch/$block" > "$receipt/exclusive.log" 2>&1 || rc=$?
    printf '%s\t%s\t%s\n' "$before" "$(date +%s%N)" "$rc" > "$receipt/wrapper.tsv"
    printf '%s %s cores %s\n' "$case_id" "$count" "$rc"
    if ((rc != 0)); then failed=1; fi
}
case "$pace" in
    nightly|targeted)
        while IFS=$'\t' read -r case_id _ _ _ counts _ _ _; do
            if [[ "$case_id" == case ]]; then continue; fi
            IFS=, read -r -a core_counts <<< "$counts"
            for count in "${core_counts[@]}"; do measure "$case_id" "$count"; done
        done < <("$portfolio" list "$pace")
        ;;
    pmu|memory)
        for count in 1 2 4 8; do measure many-units "$count"; done
        ;;
    *) exit 2 ;;
esac
printf '%s\n' "$failed" > "$receipt_root.status"
exit "$failed"
