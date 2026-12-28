#!/bin/bash
# pair.sh BASE HEAD: both units, HEAD against BASE (counts are kept in /tmp/{l,m}NAME.cnt)
M=/root/wf-inputs/corpus/libc/musl
one(){ [ -f /tmp/l$1.cnt ] || (cd /root/wf-inputs/lua/src; /root/t4/step/step /tmp/l$1.cnt /root/t4/$1/buster-cc -w -DLUA_USE_LINUX -c lobject.c -o /tmp/x$1.o)
 [ -f /tmp/m$1.cnt ] || (cd $M; /root/t4/step/step /tmp/m$1.cnt /root/t4/$1/buster-cc -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $(cat /root/t4/musl.inc) -c src/stdio/fread.c -o /tmp/y$1.o); }
one $1 & one $2 & wait
for u in l m; do python3 /root/t4/step/sum.py /root/t4/$1/buster-cc /tmp/$u$1.cnt /root/t4/$2/buster-cc /tmp/$u$2.cnt 14; done
