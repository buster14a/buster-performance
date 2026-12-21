#!/usr/bin/env bash
# One lock hold: B1 on sqlite3.c with the second harness, arms stock and leaf modes 0, 2 and 3, each in the B1
# record's three modes, every round in a fresh random order (bash RANDOM, seed given), so that no configuration
# always follows the same one.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
ROUNDS="${1:-31}"
OUT="${2:-out/b1v2_runs.tsv}"
RANDOM="${3:-5701}"
mkdir -p out
{
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "${OUT%.tsv}.env.log"
cfgs=()
for arm in stock m0 m2 m3; do
    for mode in fe_only skip_fin full; do
        cfgs+=("$arm:$mode")
    done
done
n=${#cfgs[@]}
printf 'round\tpos\tarm\tmode\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u\n' > "$OUT"
tmp="$(mktemp)"
run_one()
{
    local arm="$1" mode="$2" round="$3" pos="$4"
    local exe="bin/b1v2" lm=0
    case "$arm" in stock) exe="bin/b1_stock" ;; m*) lm="${arm#m}" ;; esac
    local mflags=()
    case "$mode" in
        fe_only)  mflags=(--fe-only) ;;
        skip_fin) mflags=(--skip-finalize --no-verify) ;;
        full)     mflags=(--no-verify) ;;
    esac
    WF_B1_LEAF_MODE="$lm" taskset -c "$CPU" perf stat -x, -e "$EV" -o "$tmp" -- "$exe" --file "$SQL_C" "${mflags[@]}" "${SQL_FLAGS[@]}" > /dev/null
    if [ "$round" != warm ]; then
        printf '%s\t%s\t%s\t%s\t%s\n' "$round" "$pos" "$arm" "$mode" "$(grep -v '^#' "$tmp" | grep -v '^$' | cut -d, -f1 | paste -sd '\t')" >> "$OUT"
    fi
}
for c in "${cfgs[@]}"; do
    run_one "${c%%:*}" "${c##*:}" warm 0
done
for ((r = 0; r < ROUNDS; r += 1)); do
    order=("${cfgs[@]}")
    for ((i = n - 1; i > 0; i -= 1)); do
        j=$((RANDOM % (i + 1)))
        t="${order[$i]}"
        order[$i]="${order[$j]}"
        order[$j]="$t"
    done
    for ((k = 0; k < n; k += 1)); do
        c="${order[$k]}"
        run_one "${c%%:*}" "${c##*:}" "$r" "$k"
    done
done
rm -f "$tmp"
cat /proc/loadavg >> "${OUT%.tsv}.env.log"
wc -l "$OUT"
