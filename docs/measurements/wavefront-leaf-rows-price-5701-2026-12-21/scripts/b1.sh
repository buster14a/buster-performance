#!/usr/bin/env bash
# One lock hold: B1 on sqlite3.c, arms stock and leaf modes 0 to 3, each in the B1 record's three modes
# (front end only, lowering without the SSA finalize, all of B1), interleaved, the order rotated every round.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
ROUNDS="${1:-15}"
OUT="${2:-out/b1_runs.tsv}"
mkdir -p out
{
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "${OUT%.tsv}.env.log"
cfgs=()
for arm in stock m0 m1 m2 m3; do
    for mode in fe_only skip_fin full; do
        cfgs+=("$arm:$mode")
    done
done
n=${#cfgs[@]}
printf 'round\tarm\tmode\tcycles_u\tinstructions_u\tbranches_u\tbranch_misses_u\n' > "$OUT"
tmp="$(mktemp)"
run_one()
{
    local arm="$1" mode="$2" round="$3"
    local exe="bin/b1" lm=0
    case "$arm" in stock) exe="bin/b1_stock" ;; m*) lm="${arm#m}" ;; esac
    local mflags=()
    case "$mode" in
        fe_only)  mflags=(--fe-only) ;;
        skip_fin) mflags=(--skip-finalize --no-verify) ;;
        full)     mflags=(--no-verify) ;;
    esac
    WF_B1_LEAF_MODE="$lm" taskset -c "$CPU" perf stat -x, -e "$EV" -o "$tmp" -- "$exe" --file "$SQL_C" "${mflags[@]}" "${SQL_FLAGS[@]}" > /dev/null
    if [ "$round" != warm ]; then
        printf '%s\t%s\t%s\t%s\n' "$round" "$arm" "$mode" "$(grep -v '^#' "$tmp" | grep -v '^$' | cut -d, -f1 | paste -sd '\t')" >> "$OUT"
    fi
}
for c in "${cfgs[@]}"; do
    run_one "${c%%:*}" "${c##*:}" warm
done
for ((r = 0; r < ROUNDS; r += 1)); do
    for ((k = 0; k < n; k += 1)); do
        c="${cfgs[$(((k + r * 7) % n))]}"
        run_one "${c%%:*}" "${c##*:}" "$r"
    done
done
rm -f "$tmp"
cat /proc/loadavg >> "${OUT%.tsv}.env.log"
wc -l "$OUT"
