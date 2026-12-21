#!/bin/bash
# usage: start.sh PAD [REPS]   cycles, instructions and page faults of one process on a tiny unit, each unit warmed
# once uncounted per binary, five rounds in rotated order. Arms: base; head; same (a second copy of the base's file);
# nested (the first head: the engine called under the check's frame, main in the start section); moved (the second
# head: the engine on the entry's own stack, main still in the start section, so memcpy and what follows it in .text
# sit 32 bytes lower than in base).
set -uo pipefail
D=~/buster-fast-bench/5672-claude
P="$1"; R="${2:-300}"
T=/dev/shm/wf5672_start; mkdir -p $T; cd $T || exit 1
printf 'int x;\n' > empty.c
printf '#include <stdio.h>\nint x;\n' > stdio.c
EV=cycles:u,cycles:k,page-faults,instructions:u,instructions:k
echo "== start pad=$P reps=$R $(date -u +%FT%TZ) load: $(cat /proc/loadavg)"
ps -eo pcpu,psr,comm --sort=-pcpu | head -4
run() { # round, unit, name
    local out
    $D/bin/$3-cc-p$P -c -w $2.c -o o.o || { echo "FAILED $3 $2"; exit 1; }
    out=$(taskset -c 2 perf stat -r $R -x, -e $EV $D/bin/$3-cc-p$P -c -w $2.c -o o.o 2>&1)
    echo "round=$1 unit=$2 arm=$3 $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.2f ", $3, $1; else printf "%s=%.4fM ", $3, $1/1e6 }')"
}
round=0
for order in "base head same nested moved" "head same nested moved base" "same nested moved base head" "nested moved base head same" "moved base head same nested"; do
    for unit in empty stdio; do
        for name in $order; do
            run $round $unit $name
        done
    done
    round=$((round + 1))
done
echo "== end load: $(cat /proc/loadavg)"
cd /; rm -rf $T
