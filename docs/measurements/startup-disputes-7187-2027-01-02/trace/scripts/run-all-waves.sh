#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Orchestrate 1 host-info hold + 7 cycle-aligned trace holds (cyc0..cyc6) on benchpress.
# Each cycle hold runs 4 matched rounds (2 PS + 2 SP, all 4 copies once, pad 0 then pad 1056
# per round) over the EXACT SAME 16 persistent physical tmpfs inodes (4 per arm x pad),
# cleaning up the two /dev/shm copy directories cleanly on exit.
# Every hold runs separately under ~/buster-fast-bench/exclusive.sh with timeout 105s.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
test -z "${BUSTER_9700X_HELD:-}"

cleanup_copies() {
    if [[ -f trace-state/copy-dirs.env ]]; then
        # shellcheck source=/dev/null
        source trace-state/copy-dirs.env
        for d in "${d_p0:-}" "${d_p1056:-}"; do
            if [[ -n "$d" && "$d" == /dev/shm/wf7187-units.* && -d "$d" ]]; then
                rm -f -- "$d"/a04c?? "$d"/a05c?? "$d"/tmp.o
                rmdir -- "$d" 2>/dev/null || true
            fi
        done
    fi
}
trap cleanup_copies EXIT

bash trace-scripts/hold host-info bash trace-scripts/collect-host-info.sh
test "$(tail -1 holds/host-info.log)" = exit=0
echo "DONE host-info"

for cyc in 0 1 2 3 4 5 6; do
    mapfile -t specs < <(awk -F'\t' -v w="$cyc" 'NR>1 && $1==w { printf "%s:%s:%s\n", $2, $9, $6 }' trace-pins/schedule-28.tsv)
    test "${#specs[@]}" = 4
    bid="cyc${cyc}"
    bash trace-scripts/hold "$bid" bash trace-scripts/trace-wave.sh "$bid" "${specs[@]}"
    test "$(tail -1 "holds/$bid.log")" = exit=0
    echo "DONE $bid"
done

echo "ALL_7_CYCLES_DONE"
