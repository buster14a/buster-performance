#!/bin/bash
# stat.sh ROUNDS: user and kernel cycles of main's and step 1's driver on sqlite3.c -O2, at each of the sweep's placements. Order: main, head, head, main.
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; W=/dev/shm/5620c; mkdir -p $W; o=$D/stat.txt
echo "# $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o
for p in $(ls $D/bin | sed -n 's/^base-p//p' | sort -n); do for a in base head; do cp $D/bin/$a-p$p $W/$a.$p; echo "# $a.$p $(sha256sum < $W/$a.$p | cut -c1-16)" >> $o; done; done
for ((r = 0; r <= $1; r += 1)); do for p in $(ls $D/bin | sed -n 's/^base-p//p' | sort -n); do for a in base head head base; do
    perf stat -x, -e cycles:u,cycles:k,instructions:u,instructions:k,branch-misses:u,page-faults -o $W/s taskset -c 2 $W/$a.$p -O2 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C $C/sqlite3.c -o $W/x.o; s=$?
    echo "$a $p $r $s $(grep -E 'cycles|instr|branch|faults' $W/s | cut -d, -f1 | tr '\n' ' ')$(sha256sum < $W/x.o | cut -c1-8)" >> $o
done; done; done; rm -rf $W; echo "# end $(date -u +%FT%TZ)" >> $o
