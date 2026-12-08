#!/bin/bash
# start_compare.sh A B: the start order's section (.text.buster_start) of compiler-A and compiler-B: its size, the
# bytes that differ, how many of them are in the vector path and its tables (tier0_validate_accepts to the end of
# tier0_preserve_valid, by A's first addresses), and whether those functions are at the same addresses there.
cd ~/buster-fast-bench/3450-claude-epic || exit 1
a=$1; b=$2
for c in $a $b; do
    objcopy -O binary --only-section=.text.buster_start compiler-$c /dev/shm/claude-epic-3450-$c.start
    echo "$c: $(wc -c < /dev/shm/claude-epic-3450-$c.start) bytes, sha256 $(sha256sum < /dev/shm/claude-epic-3450-$c.start | cut -d' ' -f1)"
done
start=$(readelf -SW compiler-$a | awk '$2 == ".text.buster_start" || $3 == ".text.buster_start" {for (i = 1; i <= NF; i++) if ($i == "PROGBITS") print $(i + 1)}')
first=$(grep -m1 " tier0_validate_accepts$" compiler-$a.nm | cut -d' ' -f1)
last=$(grep -m1 " tier0_preserve_valid$" compiler-$a.nm | cut -d' ' -f1)
echo "section at 0x$start; the vector path and its tables from 0x$first to 0x$last and 0x200 more"
cmp -l /dev/shm/claude-epic-3450-$a.start /dev/shm/claude-epic-3450-$b.start | awk -v s=$((16#$start)) -v f=$((16#$first)) -v l=$((16#$last + 512)) '
    { o = $1 - 1 + s; n++; if (o >= f && o < l) inside++; if (o != previous + 1) runs++; previous = o }
    END { printf "%d bytes differ, in %d runs; %d of them in the vector path and its tables\n", n, runs, inside }'
for f in tier0_validate_accepts tier0_scan_tables tier0_scan_parameter_places tier0_scan_record_arguments tier0_scan_result_objects tier0_preserve_valid; do
    echo "$f: $(grep -m1 " $f$" compiler-$a.nm | cut -d' ' -f1) $(grep -m1 " $f$" compiler-$b.nm | cut -d' ' -f1)"
done
rm -f /dev/shm/claude-epic-3450-*.start
