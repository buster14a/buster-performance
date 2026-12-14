#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
output=$1
mkdir "$output"
cd -- "$root"
{
    for name in buster.commit compiler.sha256 build-config.sha256 clang.version; do
        printf '\n## %s\n' "$name"
        cat "$name"
    done
    printf '\n## Build and preparation\n'
    sed -e 's/^exclusive.sh: waiting for the 9700X, held by:.*/exclusive.sh: waited for the 9700X/' \
        -e '/^  title:/d' -e '/^  link:/d' prepare.log
    printf '\n## Source and harness hashes\n'
    find docs/measurements -type f -print0 | sort -z | xargs -0 sha256sum
} > "$output/build.txt"
printf 'profile\tcase\tcores\tcpus\tstatus\tqualification_ns\tblock_ns\tin_lock_ns\touter_ns\n' > "$output/blocks.tsv"
printf 'profile\tcase\tcores\tmetric\tsamples\tmin\tmedian\tmax\n' > "$output/summaries.tsv"
printf 'case\tcores\tmemory_peak_bytes\n' > "$output/memory.tsv"
printf 'profile\tcase\tcores\tphase\tsha256\toutput\n' > "$output/output-checks.tsv"
printf 'profile\tcase\tcores\tcapture\tround\tline\tlabel\trun\twarmup\tstatus\twall_ns\tspan_ns\tsettle_ns\tuser_us\tsys_us\tminflt\tmajflt\tnvcsw\tnivcsw\tmaxrss_kb\tlate_user_us\tlate_sys_us\tlate_minflt\tlate_count\tcounters\n' > "$output/observations.tsv"
cp -- pilot.sh collect.sh "$output/"
for profile in nightly targeted pmu memory; do
    [[ -r "$profile.results" ]] || continue
    result_base=$(cat "$profile.results")
    for receipt in "$profile"/*; do
        [[ -f "$receipt/selection.tsv" && -f "$receipt/wrapper.tsv" ]] || continue
        IFS=$'\t' read -r case_id count cpus < "$receipt/selection.tsv"
        result=$result_base/$case_id-$count
        IFS=$'\t' read -r start finish status < "$receipt/wrapper.tsv"
        outer=$((finish-start))
        inside=NA
        if [[ -f "$receipt/in-lock.tsv" ]]; then
            IFS=$'\t' read -r start finish exit_status < "$receipt/in-lock.tsv"
            [[ "$exit_status" == "$status" ]]
            inside=$((finish-start))
        fi
        qualification=NA
        block=NA
        [[ ! -r "$result/qualification-ns" ]] || qualification=$(cat "$result/qualification-ns")
        [[ ! -r "$result/block-ns" ]] || block=$(cat "$result/block-ns")
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
            "$profile" "$case_id" "$count" "$cpus" "$status" "$qualification" "$block" "$inside" "$outer" >> "$output/blocks.tsv"
        {
            printf '\n## %s %s %s cores\n' "$profile" "$case_id" "$count"
            # The holder's identity is recorded separately by this campaign.
            # Omit the previous holder's command, title and session link.
            sed -e 's/^exclusive.sh: waiting for the 9700X, held by:.*/exclusive.sh: waited for the 9700X/' \
                -e '/^  title:/d' -e '/^  link:/d' "$receipt/exclusive.log"
            for file in "$receipt/acquired.txt" "$result"/{identity.txt,commands.list,busy-before,busy-after,load-before,load-after}; do
                [[ -r "$file" ]] || continue
                printf '\n### %s\n' "${file##*/}"
                if [[ "${file##*/}" == busy-* ]]; then head -11 "$file"; else cat "$file"; fi
            done
        } >> "$output/host-receipts.txt"
        if [[ -r "$result/summary.tsv" ]]; then
            awk -v tag="$profile\t$case_id\t$count" 'FNR>1 {print tag "\t" $0}' "$result/summary.tsv" >> "$output/summaries.tsv"
        fi
        for scope in "$result" "$result"/sample-[0-9]* "$result"/memory; do
            [[ -r "$scope/observations.tsv" ]] || continue
            capture=${scope#"$result"}
            capture=${capture#/}
            awk -v tag="$profile\t$case_id\t$count\t${capture:-main}" 'FNR>1 {print tag "\t" $0}' "$scope/observations.tsv" >> "$output/observations.tsv"
        done
        for scope in "$result/reference" "$result/selected" "$result" "$result"/sample-[0-9]*; do
            [[ -r "$scope/output.sha256" ]] || continue
            stage=${scope#"$result"}
            stage=${stage#/}
            awk -v tag="$profile\t$case_id\t$count\t${stage:-final}" '{print tag "\t" $1 "\t" $2}' "$scope/output.sha256" >> "$output/output-checks.tsv"
        done
        if [[ -r "$result/memory/cgroup-peak-bytes" ]]; then
            printf '%s\t%s\t%s\n' "$case_id" "$count" "$(cat "$result/memory/cgroup-peak-bytes")" >> "$output/memory.tsv"
        fi
    done
done
