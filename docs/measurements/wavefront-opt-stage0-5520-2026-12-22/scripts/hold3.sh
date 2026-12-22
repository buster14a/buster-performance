#!/bin/bash
# hold3.sh: one hold: the -O0 driver sampled as hold.sh samples the optimizing one, for the same split
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; W=/dev/shm/5520s3; mkdir -p $W out; o=out/samples.cc.txt; cp wf-cc $W/wf-cc; chmod +x $W/wf-cc
echo "# $(date -u +%FT%TZ) load $(cut -d" " -f1-3 /proc/loadavg)" >> $o
while read -r name ev c runs; do rm -f $W/ips; for r in $(seq $runs); do perf record -q -e $ev -c $c -o $W/p.data taskset -c 2 $W/wf-cc -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -c sqlite3.c -o $W/a.o 2>> $W/err || echo "# FAIL $name $r" >> $o
    perf script -i $W/p.data -F comm,ip 2>> $W/err | awk "\$1==\"wf-cc\"{print \$2}" >> $W/ips; done
  echo "# event $name $ev period $c runs $runs samples $(wc -l < $W/ips)" >> $o; sort $W/ips | uniq -c | awk -v n=$name "{print n,\$2,\$1}" >> $o; done < events.cc
rm -r $W
