#!/bin/bash
# forms.sh BINARY LABEL FILE: CPU seconds of each interpreter form (the three longest children) by cpu-clock samples at 1 kHz.
PERF=/usr/lib/linux-tools/6.8.0-151-generic/perf
S=${SCRATCH:?set SCRATCH to a work directory}
bin=$1; label=$2; file=$3
$PERF record -q -e cpu-clock:u -F 1000 -o $S/prof/$label.data -- $bin test-ssa-source --typed --tier1 $file > $S/prof/$label.out 2>&1
grep -q 'passed=1' $S/prof/$label.out || echo "$label FAILED"
$PERF report -q -i $S/prof/$label.data --sort pid -n --stdio 2>/dev/null | awk -v l=$label '{n=$2; s=n/1000.0; printf "%s %s %.1fs\n", l, $3, s}' | sort -k3 -t' ' -rn | head -4
