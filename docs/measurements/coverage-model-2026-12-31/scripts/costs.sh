#!/usr/bin/env bash
# costs.sh OUT: PROTOCOL.md, B5. What 6,000 fresh cases of each of wf_gen's modes cost with buster-cc and with buster-opt -O2 of H, one job, by who
# spends the CPU time (childtime.c), and what a program in a unit of its own costs (pairs/run.py's contexts of the control, 200 of them).
# OUT gets milliseconds for 1,000 cases. The cases begin at 510,000,001: clang 23.1.8 itself crashes on `init` case 500,000,116, and wf_gen then gives up.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
here=$(cd "$(dirname "$0")/.." && pwd)
out=$1
work=$(mktemp -d "$cov/costs-XXXXXX")
trap 'rm -rf "$work"' EXIT
clang -O2 -shared -fPIC "$here/scripts/childtime.c" -o "$work/childtime.so" -ldl
printf 'mode\tdriver\tcases\tpart\tms per 1,000 cases\n' > "$out"
for mode in init expr wide; do
    for driver in cc opt; do
        bin=$cov/bin/00bf3038/$driver
        args=(--wf-cc "$bin")
        [ $driver = cc ] || args+=(--wf-arg -O2)
        CHILDTIME=$work/$mode-$driver.tsv CHILDTIME_OURS=$bin LD_PRELOAD=$work/childtime.so "$cov/tools/wf_gen" run --mode $mode --cases 510000001..510006000 --no-shrink --jobs 1 "${args[@]}" > "$work/log" 2>&1 || true
        tail -2 "$work/log" | head -1 | cut -c1-200 >&2
        awk -F'\t' -v m=$mode -v d=$driver '{ s[$1] += $2 } END { for (k in s) printf "%s\t%s\t6000\t%s\t%.0f\n", m, d, k, s[k] / 6000 }' "$work/$mode-$driver.tsv" | sort -t$'\t' -k5,5nr >> "$out"
    done
done
TIMEFORMAT='%U %S'
one=$({ time JOBS=1 CONTEXTS=200 SEED=cost/ python3 -B "$here/pairs/run.py" "$work/pairs" control@00bf3038:cc > /dev/null; } 2>&1 | tail -1)
echo "$one" | awk '{ printf "a unit of its own\tcc, twice\t200\tall\t%.0f\n", ($1 + $2) * 1000 / 200 * 1000 }' >> "$out"
cat "$out"
