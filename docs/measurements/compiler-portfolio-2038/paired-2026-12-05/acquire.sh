#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export EXCLUSIVE_OWNER=codex-2038
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2038
export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
export PATH="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
root=$PWD
script="$root/head/tools/ci/compiler-portfolio-profile.sh"
export BUSTER_PORTFOLIO_HOST=$( { uname -srv; lscpu; grep -m1 '^microcode' /proc/cpuinfo; } | sha256sum | cut -d' ' -f1)
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
if [[ ${1-} == in-lock ]]; then
    cohort=$2 profile=$3 cores=$4 base=$5 head=$6 receipt=$7
    started=$(date +%s%N)
    cp /var/lib/buster-9700x/owner "$receipt/lock-owner.txt"
    scratch=$(mktemp -d "$root/portfolio-tmp.XXXXXXXX")
    trap 'rm -rf -- "$scratch"' EXIT
    status=0
    timeout -k 12s 150s "$root/prepared/supervisor" build bash "$script" run "$profile" "$cores" \
        "$base" "$head" "$corpus" "$scratch" "$receipt/capture" || status=$?
    printf '%s\t%s\t%s\n' "$started" "$(date +%s%N)" "$status" > "$receipt/in-lock.tsv"
    exit "$status"
fi
mkdir "$root/matrix"
{
    uname -srv
    clang --version
    lscpu -p=CPU,CORE,SOCKET,ONLINE
    for side in base head; do
        git -C "$side" rev-parse HEAD HEAD^{tree}
        sha256sum "$side/build/compiler"
    done
    sha256sum head/tools/ci/compiler-portfolio*.sh head/tools/performance/paired.c head/tools/performance/plans/compiler-portfolio-v1.json
} > "$root/matrix/identities.txt"
lock=$HOME/buster-fast-bench/exclusive.sh
for cohort in aa paired; do
    base="$root/base"
    head="$root/head"
    if [[ "$cohort" == aa ]]; then head=$base; fi
    for profile in nightly targeted; do
        for cores in 1 2 4 8; do
            receipt="$root/matrix/$cohort-$profile-$cores"
            mkdir "$receipt"
            started=$(date +%s%N)
            status=0
            EXCLUSIVE_TITLE="Portfolio $cohort $profile on $cores cores" timeout -k 15s 690s "$lock" \
                bash "$root/native-portfolio.sh" in-lock "$cohort" "$profile" "$cores" "$base" "$head" "$receipt" \
                > "$receipt/exclusive.log" 2>&1 || status=$?
            printf '%s\t%s\t%s\n' "$started" "$(date +%s%N)" "$status" > "$receipt/wrapper.tsv"
            printf '%s %s %s %s\n' "$cohort" "$profile" "$cores" "$status"
        done
    done
done
date -u +%FT%TZ > "$root/matrix/finished"
