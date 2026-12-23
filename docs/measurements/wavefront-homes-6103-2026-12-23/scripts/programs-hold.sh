#!/bin/bash
# hold3.sh ARMS PAD KIND:ROUNDS...: hold.sh for any arms, given as label:build,...; the order turns round after every round
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; AR=${1//,/ }; n=$2; shift 2; W=/dev/shm/homes6103; mkdir -p $W out; EV=cycles:u,instructions:u,branch-misses:u,cycles:k,ls_bad_status2.stli_other:u
one() { local l=$1; shift; perf stat -x, -e $EV -o $W/st taskset -c 2 "$@" > $W/out 2>&1; local s=$?
  echo "$l $s $(grep -E 'cycles|instr|branch|stli' $W/st | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' $W/out | md5sum | cut -c1-8)" >> $o; }
for kr in "$@"; do k=${kr%:*}; R=${kr#*:}; o=out/$k.$n.txt; echo "# $k $n rounds $R arms $AR $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; F=; B=
  for x in $AR; do cp --reflink=never exe/${x#*:}.$k.$n $W/${x%:*}; chmod +x $W/${x%:*}; F="$F ${x%:*}"; B="${x%:*} $B"; done; [ $k = rad ] && cp raddbg_c0g $W/input
  for ((r=0;r<R;r++)); do A=$F; [ $((r%2)) = 1 ] && A=$B
    for a in $A; do case $k in
      st) one "st $n $a $r" $W/$a --size 25 --verify --testset main;;
      lua) for s in arithmetic calls closures strings tables; do one "$s $n $a $r" $W/$a lua/$s.lua; done;;
      rad) rm -f $W/o.rdi; one "rad $n $a $r" $W/$a --rdi $W/input --out:$W/o.rdi --thread_count:1; echo "# rdi $a $r $(sha256sum < $W/o.rdi | cut -c1-10)" >> $o;;
      al|t2) taskset -c 2 $W/$a bench all 0 > $W/out 2>&1 || echo "# FAIL $a $r" >> $o; sed "s/^/$a $n $r /" $W/out >> $o;; esac; done; done
  echo "# end $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; done; rm -r $W
