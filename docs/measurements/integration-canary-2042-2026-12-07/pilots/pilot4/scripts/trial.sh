#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# One whole-suite integration-canary attempt (buster#2042), run inside ONE exclusive.sh acquisition.
#   trial.sh ATTEMPT_DIRECTORY KIND TRIAL TARGET LEASE_ID
# KIND is aa, slowdown or candidate; TARGET is a sentinel id for a slowdown, "-" otherwise.
# Every sentinel runs in the fixed order of frozen/suite.sh. For a slowdown attempt only TARGET's head is the
# degraded build; the others compare base with base. Each sentinel's distinct executables are output-checked before
# its capture; a failed check skips that capture and the attempt stays incomplete. Nothing here retries.
set -uo pipefail
export LC_ALL=C TZ=UTC
acquired=$(date +%s%N)
attempt=$1 kind=$2 trial=$3 target=$4 lease=$5
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
# shellcheck source=/dev/null
source "$root/frozen/suite.sh"
printf '%s\n' "$acquired" > "$attempt/acquired_ns"
cp /var/lib/buster-9700x/owner "$attempt/lock-owner.txt" 2>/dev/null || true
cat /proc/loadavg > "$attempt/load-before"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15 > "$attempt/busy-before"
grep -E '^(compact_stall|thp_fault_alloc|thp_fault_fallback|pgmigrate_success) ' /proc/vmstat > "$attempt/vmstat-before"
hash() { sha256sum | cut -d' ' -f1; }
now_ns() { date +%s%N; }
# Busy jiffies of every online CPU except the measurement CPU, from /proc/stat.
foreign_jiffies()
{
    awk -v cpu="cpu$measure_cpu" '$1 ~ /^cpu[0-9]+$/ && $1 != cpu {busy += $2 + $3 + $4 + $7 + $8 + $9} END {print busy + 0}' /proc/stat
}
hz=$(getconf CLK_TCK)
# Waits for one second in which the other CPUs averaged less than foreign_limit busy CPUs, at most settle_limit
# seconds, and prints the seconds waited. The capture runs either way; its own foreign load decides contamination.
settle()
{
    local waited=0 a b
    while ((waited < settle_limit)); do
        a=$(foreign_jiffies)
        sleep 1
        b=$(foreign_jiffies)
        waited=$((waited + 1))
        if awk -v j=$((b - a)) -v hz="$hz" -v limit="$foreign_limit" 'BEGIN {exit !(j / hz < limit)}'; then break; fi
    done
    printf '%s\n' "$waited"
}
# Who waits for the lock now (exclusive.sh's and the runner hooks' blocked `flock`s): seconds waited so far, user and
# the waiting command line, so that the record shows whom each hold delayed.
waiters()
{
    ps -eo pid=,ppid=,etimes=,user:24=,args= | awk '$5 ~ /(^|\/)flock$/ && $0 ~ /buster-9700x\/lock| 9$/ {print $2, $3, $4}' |
        while read -r parent seconds user; do
            printf '%s\t%s\t%s\n' "$seconds" "$user" "$(tr '\0' ' ' < "/proc/$parent/cmdline" 2>/dev/null | cut -c1-240)"
        done
}
host_identity()
{
    {
        printf 'benchpress Ryzen 7 9700X, measurement CPU %s\n' "$measure_cpu"
        uname -sr
        grep -m1 '^model name' /proc/cpuinfo
        grep -m1 '^microcode' /proc/cpuinfo
        cat "/sys/devices/system/cpu/cpu$measure_cpu/cpufreq/scaling_governor" /sys/kernel/mm/transparent_hugepage/enabled
        cat /sys/devices/system/cpu/online
    } | hash
}
waiters > "$attempt/waiters-before"
host=$(host_identity)
printf '%s\n' "$host" > "$attempt/host-identity"
clean_host=true
[[ "$host" == "$frozen_host" ]] || clean_host=false
complete=true
contaminated=false
measure_start=
measure_end=
results=()
for sentinel in "${sentinels[@]}"; do
    out="$attempt/$sentinel"
    mkdir "$out"
    head_side=base
    if [[ "$kind" == candidate ]]; then head_side=candidate; fi
    if [[ "$kind" == slowdown && "$target" == "$sentinel" ]]; then head_side=slowdown; fi
    ppm=0
    if [[ "$head_side" == slowdown ]]; then ppm=$slowdown_ppm; fi
    sentinel_setup "$sentinel"
    # Exact receipts of what will run, hashed before any of it runs.
    base_bins=()
    head_bins=()
    for layout in "${layouts[@]}"; do
        base_bins+=("$(hash < "$(executable "$sentinel" base "$layout")")")
        head_bins+=("$(hash < "$(executable "$sentinel" "$head_side" "$layout")")")
    done
    # Output check: every distinct executable once, before timing. Products and observations stay in /dev/shm until
    # the capture ends, so that no write to the host's btrfs (compressed, encrypted) is flushed while it runs.
    shm=$(mktemp -d "/dev/shm/canary-2042.XXXXXXXX")
    validated=true
    sides=(base)
    if [[ "$head_side" != base ]]; then sides+=("$head_side"); fi
    for side in "${sides[@]}"; do
        for layout in "${layouts[@]}"; do
            check_output "$sentinel" "$side" "$layout" "$shm/check" >> "$shm/checks.log" 2>&1 || validated=false
        done
    done
    builds=()
    for role in main head main-again; do
        side=base
        if [[ "$role" == head ]]; then side=$head_side; fi
        for layout in "${layouts[@]}"; do builds+=(--build "$role" "$(executable "$sentinel" "$side" "$layout")"); done
    done
    status=partial
    elapsed_ms=null
    foreign=null
    settled=null
    if "$validated"; then
        sentinel_arguments "$sentinel" "$shm"
        sync
        settled=$(settle)
        before=$(foreign_jiffies)
        started=$(now_ns)
        if [[ -z "$measure_start" ]]; then measure_start=$started; fi
        if (cd -- "$(sentinel_directory "$sentinel")" && env "${measure_env[@]}" timeout --kill-after=5s "$capture_timeout" taskset -c "$measure_cpu" \
            "$collector" time-runs --runs "$rounds" --warmups "$warmups" --copies "$copies" --directory "$shm" "${builds[@]}" \
            --list "${arguments[@]}") > "$shm/observations.txt" 2> "$shm/time-runs.err"; then
            status=complete
        fi
        ended=$(now_ns)
        measure_end=$ended
        after=$(foreign_jiffies)
        elapsed_ms=$(awk -v a="$started" -v b="$ended" 'BEGIN {printf "%.3f", (b - a) / 1e6}')
        # Mean busy CPUs outside the measurement CPU over the capture (USER_HZ jiffies).
        foreign=$(awk -v j=$((after - before)) -v a="$started" -v b="$ended" -v hz="$hz" 'BEGIN {printf "%.4f", j / hz / ((b - a) / 1e9)}')
        if awk -v f="$foreign" -v limit="$foreign_limit" 'BEGIN {exit !(f >= limit)}'; then
            contaminated=true
        fi
    else
        : > "$shm/observations.txt"
        complete=false
    fi
    for file in checks.log observations.txt time-runs.err; do
        if [[ -e "$shm/$file" ]]; then cp -- "$shm/$file" "$out/$file"; fi
    done
    rm -rf -- "$shm"
    [[ "$status" == complete ]] || complete=false
    sentinel_clean=$clean_host
    if [[ "$foreign" != null ]] && awk -v f="$foreign" -v limit="$foreign_limit" 'BEGIN {exit !(f >= limit)}'; then sentinel_clean=false; fi
    printf '%s\t%s\t%s\t%s\t%s\n' "$sentinel" "$elapsed_ms" "$foreign" "$status" "$settled" >> "$attempt/sentinels.tsv"
    jq -n --arg id "canary-2042-$lease-$sentinel" --arg date "$(date -u +%FT%TZ)" --arg status "$status" \
        --arg revision "$collector_source" --arg plan "$(hash < "$(plan_path "$sentinel")")" \
        --arg toolchain "$(identity "$sentinel" toolchain)" --arg corpus "$(identity "$sentinel" corpus)" --arg host "$host" \
        --arg harness "$(identity "$sentinel" harness)" --arg recipe "$(identity "$sentinel" recipe)" \
        --arg base "$(side_source base)" --arg head "$(side_source "$head_side")" \
        --argjson a "$(printf '%s\n' "${base_bins[@]}" | jq -R . | jq -s .)" --argjson b "$(printf '%s\n' "${head_bins[@]}" | jq -R . | jq -s .)" \
        --arg obs_sha "$(hash < "$out/observations.txt")" --arg obs_bytes "$(stat -c %s "$out/observations.txt")" \
        --arg experiment "$experiment_sha256" --arg kind "$kind" --argjson trial "$trial" --arg sentinel "$sentinel" --arg lease "$lease" \
        --arg target "$target" --arg base_tree "$(side_tree base)" --arg head_tree "$(side_tree "$head_side")" \
        --arg base_bundle "$(side_bundle base)" --arg head_bundle "$(side_bundle "$head_side")" --argjson ppm "$ppm" \
        --argjson validated "$validated" --argjson clean "$sentinel_clean" --argjson foreign "$foreign" --argjson elapsed "$elapsed_ms" '
        {format:"buster-benchmark",version:1,id:$id,kind:"measured",status:$status,recorded_at:$date,
         producer:{name:"canary-trial",version:"1",revision:$revision},
         resources:[{id:"observations",format:"time-runs-v2",path:"observations.txt",sha256:$obs_sha,bytes:$obs_bytes}],
         limitations:["One CPU (2, SMT sibling offline) on benchpress; eight relative layouts per side, two copies of each compiler and four of each Lua program",
                      "Measured with BUSTER_EXIT_HELPER=0: the exit helper (huge-page collapse, #2873) is not covered",
                      "Controlled slowdowns are proportional exit spins, not distributed code regressions"],
         extensions:{
           paired:{plan_sha256:$plan,toolchain:$toolchain,corpus:$corpus,host:$host,harness:$harness,recipe:$recipe,
                   main:{source:$base,binaries:$a},head:{source:$head,binaries:$b},"main-again":{source:$base,binaries:$a}},
           canary:({plan_sha256:$experiment,evidence_kind:"native",kind:$kind,trial:$trial,sentinel:$sentinel,lease_id:$lease,
                   base_tree:$base_tree,head_tree:$head_tree,base_bundle_sha256:$base_bundle,head_bundle_sha256:$head_bundle,
                   slowdown_ppm:$ppm,output_validated:$validated,prepared_off_host:true,host_clean:$clean,
                   foreign_cpus:$foreign,elapsed_ms:$elapsed}
                   + (if $kind == "slowdown" then {target:$target} else {} end))}}' > "$out/manifest.bmf.json"
    results+=("$sentinel")
done
finished=$(now_ns)
cat /proc/loadavg > "$attempt/load-after"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -15 > "$attempt/busy-after"
grep -E '^(compact_stall|thp_fault_alloc|thp_fault_fallback|pgmigrate_success) ' /proc/vmstat > "$attempt/vmstat-after"
waiters > "$attempt/waiters-after"
measurement_ms=null
if [[ -n "$measure_start" ]]; then
    measurement_ms=$(awk -v a="$measure_start" -v b="$measure_end" 'BEGIN {printf "%.3f", (b - a) / 1e6}')
fi
"$clean_host" || contaminated=true
printf 'complete\t%s\ncontaminated\t%s\nmeasurement_ms\t%s\nin_lock_start_ns\t%s\nin_lock_end_ns\t%s\n' \
    "$complete" "$contaminated" "$measurement_ms" "$acquired" "$finished" > "$attempt/in-lock.tsv"
"$complete"
