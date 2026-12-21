#!/usr/bin/env bash
# One lock hold: B2's kernels on the dumps of leaf modes 0, 1 and 3 (all valid IR), in the B2 record's four modes
# (load only, K-LiveDCE, +K-Match, +K-RA), 10 iterations a process, interleaved, the order rotated every round.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
ROUNDS="${1:-15}"
OUT="${2:-out/b2_runs.tsv}"
ITERS="${3:-10}"
mkdir -p out
{
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "${OUT%.tsv}.env.log"
cfgs=()
for d in m0 m1 m3; do
    for mode in load live match all; do
        cfgs+=("$d:$mode")
    done
done
n=${#cfgs[@]}
printf 'round\tdump\tmode\titers\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u\n' > "$OUT"
tmp="$(mktemp)"
run_one()
{
    local d="$1" mode="$2" round="$3"
    local mflags=()
    case "$mode" in
        load) mflags=(--load-only) ;;
        *)    mflags=(--kernel "$mode") ;;
    esac
    taskset -c "$CPU" perf stat -x, -e "$EV" -o "$tmp" -- bin/b2 --dump "dumps/$d.wfir" "${mflags[@]}" --iters "$ITERS" --quiet > /dev/null
    if [ "$round" != warm ]; then
        printf '%s\t%s\t%s\t%s\t%s\n' "$round" "$d" "$mode" "$ITERS" "$(grep -v '^#' "$tmp" | grep -v '^$' | cut -d, -f1 | paste -sd '\t')" >> "$OUT"
    fi
}
for c in "${cfgs[@]}"; do
    run_one "${c%%:*}" "${c##*:}" warm
done
for ((r = 0; r < ROUNDS; r += 1)); do
    for ((k = 0; k < n; k += 1)); do
        c="${cfgs[$(((k + r * 5) % n))]}"
        run_one "${c%%:*}" "${c##*:}" "$r"
    done
done
rm -f "$tmp"
cat /proc/loadavg >> "${OUT%.tsv}.env.log"
wc -l "$OUT"
