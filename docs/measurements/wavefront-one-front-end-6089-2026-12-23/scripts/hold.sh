#!/bin/bash
# hold.sh ROUNDS: one hold of the 9700X's lock (call it through exclusive.sh): sqlite3.c with main and #5520's baseline, each with and
# without the first lowering, at two placements. A row: arm, placement, round, exit status, counters, the object's hash.
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; n=${1:-15}; W=/dev/shm/6089-first; rm -rf $W; mkdir -p $W out; o=out/first.$(date -u +%H%M%S).txt
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; F="-O2 --opt-strict -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C -c $C/sqlite3.c"
arms=(main.p0 mainnf.p0 base.p0 basenf.p0 main.p1 mainnf.p1 base.p1 basenf.p1); A=${#arms[@]}
{ echo "# $n $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)"; ps -eo psr,pcpu,etimes,comm --sort=-pcpu | sed -n 2,4p | sed 's/^/# /'; sha256sum "${arms[@]/#/bin/}" | sed 's/^/# /'; } >> $o
for a in "${arms[@]}"; do cp bin/$a $W/$a; chmod +x $W/$a; done
one() { # EVENTS ARM ROUND KIND
  perf stat -x, -e $1 -o $W/st taskset -c 2 $W/$2 $F -o $W/a.o > $W/out 2>&1; local s=$?
  echo "$4 $2 $3 $s $(grep -v '^#' $W/st | grep , | cut -d, -f1 | tr '\n' ' ')$(sha256sum < $W/a.o | cut -c1-12)" >> $o; rm -f $W/a.o
}
E1=cycles:u,instructions:u,branch-misses:u,cycles:k
E2=ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u,cycles:u
for a in "${arms[@]}"; do one $E1 $a w warm; done
for ((r=0;r<n;r++)); do for ((i=0;i<A;i++)); do one $E1 ${arms[$(( ((r%2 ? A-1-i : i) + r) % A ))]} $r run; done; done
for ((r=0;r<5;r++)); do for ((i=0;i<A;i++)); do one $E2 ${arms[$(( (i + r) % A ))]} $r miss; done; done
echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; rm -rf $W; cat $o
