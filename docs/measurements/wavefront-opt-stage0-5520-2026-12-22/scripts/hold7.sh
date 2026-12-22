#!/bin/bash
# hold7.sh: one hold: the kernel's part of the optimizing driver's compile by address, and both drivers' counters with outputs of their own
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; W=/dev/shm/5520q; mkdir -p $W; o=out/r2.kern.txt; SF="-w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite3.c"; echo "# kern2 $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" > $o
for r in $(seq 21); do for d in "opt ./wf-opt -O2 --opt-strict" "cc ./wf-cc"; do set -- $d; l=$1; shift; perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,page-faults -o $W/st taskset -c 2 "$@" $SF -o $W/$l.o; echo "cost $l $? $(grep -E 'cycles|instr|branch|faults' $W/st | cut -d, -f1 | tr '\n' ' ')" >> $o; done; done
for r in $(seq 120); do perf record -q -e cycles:k -c 100003 -o $W/p.data taskset -c 2 ./wf-opt -O2 --opt-strict $SF -o $W/opt.o 2>> $W/err; perf script --no-demangle -i $W/p.data -F comm,ip 2>> $W/err | awk '$1=="wf-opt"{print $2}' >> $W/ips; done
echo "# kernel cycles:k period 100003 runs 120 samples $(wc -l < $W/ips)" >> $o; sort $W/ips | uniq -c | awk '{print "ip",$2,$1}' >> $o; echo "# end $(date -u +%FT%TZ)" >> $o; rm -r $W
