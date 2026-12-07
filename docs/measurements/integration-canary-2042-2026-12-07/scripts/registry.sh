#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Builds buster#2042's campaign registry from the attempts as they were captured, for `paired canary`, run from ROOT
# (the directory holding frozen/ and attempts/). Every attempt directory of the schedule is listed, whatever happened to
# it; slots never attempted are left out, so the reader reports them as missing.
#   registry.sh ROOT SCHEDULE.tsv > campaign.json
# queue_ms is from the request to the lock (campaign.sh) to the trial's start inside it (trial.sh); lease_ms from that
# start to the release seen by campaign.sh, so it covers the whole hold; measurement_ms is trial.sh's span from its first
# capture to its last. A value that was not recorded is null, never zero.
set -euo pipefail
export LC_ALL=C
root=$1 schedule=$2
field() { awk -F '\t' -v k="$1" '$1 == k {print $2; found = 1} END {exit !found}' "$2" 2>/dev/null || true; }
ms() { if [[ -n "$1" && -n "$2" ]]; then awk -v a="$1" -v b="$2" 'BEGIN {printf "%.3f", (b - a) / 1e6}'; else printf 'null'; fi; }
# One attempt object a line, in schedule order, gathered by a single jq at the end: the registry outgrows a command
# line long before the schedule's 251 slots.
lines=$(mktemp)
trap 'rm -f "$lines"' EXIT
while IFS=$'\t' read -r order kind trial target; do
    [[ "$order" == order ]] && continue
    name=$(printf '%03d-%s-%03d' "$order" "$kind" "$trial")
    if [[ "$kind" == slowdown ]]; then name="$name-$target"; fi
    attempt="attempts/$name"
    [[ -d "$root/$attempt" ]] || continue
    wrapper="$root/$attempt/wrapper.tsv"
    in_lock="$root/$attempt/in-lock.tsv"
    lease=$(field lease_id "$wrapper")
    [[ -n "$lease" ]] || lease="lease-2042-$name"
    requested=$(field requested_ns "$wrapper")
    released=$(field released_ns "$wrapper")
    status=$(field status "$wrapper")
    acquired=$(cat "$root/$attempt/acquired_ns" 2>/dev/null || true)
    complete=$(field complete "$in_lock")
    contaminated=$(field contaminated "$in_lock")
    measurement=$(field measurement_ms "$in_lock")
    completed=false
    if [[ "$status" == 0 && "$complete" == true ]]; then completed=true; fi
    [[ "$contaminated" == true ]] || contaminated=false
    [[ -n "$measurement" ]] || measurement=null
    results='[]'
    while IFS=$'\t' read -r sentinel elapsed foreign capture settled; do
        manifest="$attempt/$sentinel/manifest.bmf.json"
        [[ -f "$root/$manifest" ]] || continue
        results=$(jq -c --arg sentinel "$sentinel" --arg manifest "$manifest" \
            --arg sha "$(sha256sum < "$root/$manifest" | cut -d' ' -f1)" --argjson elapsed "$elapsed" \
            '. + [{sentinel:$sentinel,manifest:$manifest,manifest_sha256:$sha,elapsed_ms:$elapsed}]' <<< "$results")
    done < <(cat "$root/$attempt/sentinels.tsv" 2>/dev/null || true)
    jq -n -c --arg kind "$kind" --argjson trial "$trial" --arg target "$target" --arg lease "$lease" \
        --argjson measurement "$measurement" --argjson lease_ms "$(ms "$acquired" "$released")" \
        --argjson queue "$(ms "$requested" "$acquired")" --argjson completed "$completed" \
        --argjson contaminated "$contaminated" --argjson results "$results" '
        {kind:$kind,trial:$trial} + (if $kind == "slowdown" then {target:$target} else {} end)
        + {lease_id:$lease,measurement_ms:$measurement,lease_ms:$lease_ms,queue_ms:$queue,
           completed:$completed,contaminated:$contaminated,results:$results}' >> "$lines"
done < "$schedule"
jq -s --arg plan "$(cat "$root/frozen/experiment.sha256")" '{version:1,plan_sha256:$plan,attempts:.}' "$lines"
