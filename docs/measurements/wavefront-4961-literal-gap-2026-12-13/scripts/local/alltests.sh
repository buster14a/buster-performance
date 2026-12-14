#!/bin/bash
# local regression suite for this session's fixes (uses build/wf/buster-wf-cc-check and buster-wf)
S=/tmp/claude-0/s/638718674231/scratchpad; CC=/home/user/buster/build/wf/buster-wf-cc-check
C=$S/corpus; M=$C/libc/musl; MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
cd $S/red && $CC -c t4.c -o t4.o && clang -O0 t4.o m4.c -o t4w && ./t4w > w.txt && diff -q c.txt w.txt > /dev/null && echo "t4 ok" || echo "t4 FAIL"
cd $S/lit && $CC -c ld.c -o ldw.o && clang -O0 ldm.c ldw.o -o ldw && ./ldw > w.ld && diff -q c.ld w.ld > /dev/null && echo "ld ok" || echo "ld FAIL"
cd $S/ld2 && $CC -c u.c -o uw.o && clang m.c uw.o sup.o -o rw && ./rw > w.txt && diff -q c.txt w.txt > /dev/null && echo "ld2 ok" || echo "ld2 FAIL"
cd $S/ac && $CC -c a.c -o w.o && clang m.c w.o -o rw && ./rw > w.txt && diff -q c.txt w.txt > /dev/null && echo "ac-a ok" || echo "ac-a FAIL"
cd $S/ac && $CC -c b.c -o bw.o && clang m2.c bw.o -o rbw && ./rbw > bw.txt && diff -q bc.txt bw.txt > /dev/null && echo "ac-b ok" || echo "ac-b FAIL"
cd $S/tern && $CC -c t.c -o f.o && clang -O0 m.c f.o -o tf && ./tf > f.txt; echo "tern: $(diff c.txt f.txt | grep -c '^>') lines differ (scalar mixed ?: expected: h1-h10)"; diff c.txt f.txt | grep '^>' | awk '{print $2}' | sort -u | tr '\n' ' '; echo
rm -rf $S/w/all && mkdir -p $S/w/all && (cd $S/w/all && $CC -c $MF $(cat $S/musl.files) 2>&1 | head -3)
cd $S/mrun && W=$S/w/all && clang drv.o $W/erff.o $W/sinl.o $W/tanl.o sup/*.o -lm -o run_wf && ./run_wf > out_wf.txt && cmp -s out_clang.txt out_wf.txt && echo "3-unit musl ok" || echo "3-unit musl FAIL"
/home/user/buster/build/wf/buster-wf --test > $S/test.out 2>&1 && echo "--test ok" || echo "--test FAIL"
cd $S/i128 && $CC -c t.c -o w.o && clang m.c w.o -o rw && ./rw > w.txt && diff -q c.txt w.txt > /dev/null && echo "i128 ok" || echo "i128 FAIL"
cd $S/arr && $CC -c t.c -o w.o && clang m.c w.o -o rw && ./rw > w.txt && diff -q c.txt w.txt > /dev/null && echo "arr ok" || echo "arr FAIL"
