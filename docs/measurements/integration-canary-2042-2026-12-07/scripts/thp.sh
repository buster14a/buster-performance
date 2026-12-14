#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#2042: each trial's transparent-huge-page and compaction activity on the host, from the /proc/vmstat counters
# trial.sh recorded when it took the lock and before it released it, beside its sentinels' capture times. A trial whose
# processes could not get huge pages shows thp_fault_fallback; the host's other tenants decide how many are free.
#   thp.sh ROOT > thp.tsv
# columns: attempt, requested (UTC), thp_fault_alloc, thp_fault_fallback, compact_stall (deltas over the hold), and each
# sentinel's capture in ms (sqlite-object, lua-unit-object, lua-arithmetic)
set -euo pipefail
export LC_ALL=C
root=$1
printf 'attempt\trequested\tthp_fault_alloc\tthp_fault_fallback\tcompact_stall\tsqlite_object_ms\tlua_unit_object_ms\tlua_arithmetic_ms\n'
for attempt in "$root"/attempts/*/; do
    [[ -f "$attempt/vmstat-before" && -f "$attempt/vmstat-after" && -f "$attempt/sentinels.tsv" ]] || continue
    requested=$(awk -F '\t' '$1 == "requested_ns" {print strftime("%Y-%m-%dT%H:%M:%SZ", $2 / 1e9, 1)}' "$attempt/wrapper.tsv")
    deltas=$(awk 'NR == FNR {before[$1] = $2; next} {after[$1] = $2}
        END {printf "%d\t%d\t%d", after["thp_fault_alloc"] - before["thp_fault_alloc"],
            after["thp_fault_fallback"] - before["thp_fault_fallback"], after["compact_stall"] - before["compact_stall"]}' \
        "$attempt/vmstat-before" "$attempt/vmstat-after")
    captures=$(awk -F '\t' '{v[$1] = $2} END {printf "%s\t%s\t%s", v["sqlite-object"], v["lua-unit-object"], v["lua-arithmetic"]}' \
        "$attempt/sentinels.tsv")
    printf '%s\t%s\t%s\t%s\n' "$(basename "$attempt")" "$requested" "$deltas" "$captures"
done
