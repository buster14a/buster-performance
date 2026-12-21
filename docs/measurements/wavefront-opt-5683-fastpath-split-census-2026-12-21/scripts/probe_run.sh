#!/usr/bin/env bash
# Runs the cycles probe on the 9700X (one exclusive.sh hold): base, split and base2 (a second copy of base, the A/A
# control) for each link order, interleaved, arm order rotated each (round, order), CPU 2, perf stat cycles:u and
# instructions:u. Every run's exit status is recorded. Writes probe.tsv beside this script.
set -uo pipefail
D=$(cd "$(dirname "$0")" && pwd)
ROUNDS=${ROUNDS:-11}
SCRIPTS=(calls tables closures arithmetic)
out="$D/probe.tsv"
printf 'round\tscript\tord\tarm\tcycles\tinstructions\tstatus\n' > "$out"
for s in "${SCRIPTS[@]}"; do for a in base split base2; do for o in 0 1 2; do
    taskset -c 2 "$D/lua-$a-$o" "$D/lua/$s.lua" > /dev/null || echo "warm $a-$o $s failed" >&2
done; done; done
for r in $(seq 1 "$ROUNDS"); do
    for s in "${SCRIPTS[@]}"; do
        for o in 0 1 2; do
            all=(base split base2); k=$(( (r + o) % 3 )); arms=("${all[@]:$k}" "${all[@]:0:$k}")
            for a in "${arms[@]}"; do
                res=$(perf stat -x, -e cycles:u,instructions:u -- taskset -c 2 "$D/lua-$a-$o" "$D/lua/$s.lua" 2>&1 >/dev/null)
                st=$?
                cyc=$(printf '%s\n' "$res" | awk -F, '$3 ~ /^cycles/ {print $1}')
                ins=$(printf '%s\n' "$res" | awk -F, '$3 ~ /^instructions/ {print $1}')
                printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$r" "$s" "$o" "$a" "$cyc" "$ins" "$st" >> "$out"
            done
        done
    done
done
echo "probe done rounds=$ROUNDS"
