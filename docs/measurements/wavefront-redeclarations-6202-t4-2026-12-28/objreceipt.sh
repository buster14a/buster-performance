#!/bin/bash
# objreceipt.sh BASEDIR HEADDIR OUT: the SHA-256 of each object that both drivers write for the corpora and speedtest1.c, base and head side by side
O=/dev/shm/objreceipt; mkdir -p $O; cd /tmp; : > $3
for d in cc:buster-cc: "opt:buster-opt:--wf-opt -O2"; do IFS=: read n b a <<<"$d"
  for v in base:$1 head:$2; do bash /root/t4/corp.sh $O/${v%%:*}-$n ${v#*:}/$b $a >/dev/null 2>&1; ${v#*:}/$b $a -w -c /root/t4/st/speedtest1.c -o $O/${v%%:*}-$n/speedtest1.o -I/root/wf-inputs/corpus/sqlite; done
  join <(cd $O/base-$n; find . -name '*.o' | sort | xargs sha256sum | awk '{print $2,$1}') <(cd $O/head-$n; find . -name '*.o' | sort | xargs sha256sum | awk '{print $2,$1}') | awk -v d=buster-$n '{print d,$1,$2,$3,($2==$3?"same":"DIFFERENT")}' >> $3
done; rm -r /dev/shm/objreceipt; awk '{n[$1" "$5]++} END{for(k in n) print k,n[k]}' $3; grep DIFFERENT $3 | cut -d' ' -f1,2; grep 'sqlite3.o\|speedtest1\|radbin' $3 | cut -c1-60
