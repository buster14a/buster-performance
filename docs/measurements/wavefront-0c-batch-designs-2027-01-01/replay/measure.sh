#!/usr/bin/env bash
# ./measure.sh BUSTER-WF DIR SECONDS [NAME...]: one hold's worth of measurements. Runs the inputs of DIR (or those named, without .c) in
# random order, again and again until SECONDS are over, and adds each run's counters to DIR/runs.tsv. Run it under the machine's lock,
# with SECONDS of 100 or less, and repeat with holds of its own until fit.py has enough rounds.
set -euo pipefail
wf=$(realpath "$1"); dir=$(realpath "$2"); seconds=$3; shift 3
cd "$dir"; cpu=${CPU:-2}
if [ $# -eq 0 ]; then mapfile -t every < <(basename -s .c -a ./*.c); set -- "${every[@]}"; fi
obj=$(mktemp /dev/shm/replay.XXXXXX); log=$(mktemp); trap 'rm -f "$obj" "$log"' EXIT
end=$((SECONDS + seconds)); hold=$(date -u +%Y%m%dT%H%M%S)
while ((SECONDS < end)); do
    for f in $(shuf -e "$@"); do
        ((SECONDS < end)) || break
        taskset -c "$cpu" "$wf" --perf-stages 2 "$f.c" "$obj" > "$log" 2>&1 || { cat "$log" >&2; exit 1; }
        awk -v hold="$hold" -v f="$f" -v OFS='\t' '
            /^Pass 1 / { on = 1 } /^Pass 2 / { on = 0 }
            on && ($1 == "FUNC_BODY" || $1 == "ENCODE" || $1 == "SUM_STAGES") { print hold, f, $1, $2, $3, $6; n++ }
            END { exit n != 3 }' "$log" >> runs.tsv || { echo "measure.sh: unexpected counters for $f" >&2; cat "$log" >&2; exit 1; }
    done
done
cut -f2 runs.tsv | sort | uniq -c | awk '{ n = $1 / 3; if (min == "" || n < min) min = n } END { print "fewest runs of an input so far: " min }'
