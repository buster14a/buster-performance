#!/bin/bash
# usage: one.sh COMPILER FILE -> FILE full_status full_bytes tape(1/0) reason
C=$1; f=$2
CORPUS=/home/user/corpus
MUSL=$CORPUS/libc/musl; MUSLGEN=$CORPUS/musl-generated
case $f in
  *libc/musl*) flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include" ;;
  *) flags="--predefines $CORPUS/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $CORPUS/headers/usr/lib/clang/23/include -isystem $CORPUS/headers/usr/local/include -isystem $CORPUS/headers/usr/include" ;;
esac
d=$(mktemp -d /tmp/claude-0/s/166519488038/scratchpad/census/u.XXXXXX)
unset BUSTER_NO_TAPE SOURCE_DATE_EPOCH BUSTER_TAPE BUSTER_TEST_TAPE_BAILS
timeout 60 $C --no-tape $flags -c "$f" -o $d/full.o > $d/full.txt 2>&1 < /dev/null; fs=$?
fb=$(stat -c %s $d/full.txt)
BUSTER_TEST_TAPE_BAILS=$d/bails timeout 60 $C $flags -c "$f" -o $d/tape.o > $d/tape.txt 2>&1 < /dev/null; ts=$?
tape=0; reason=-
if [ -s $d/bails ]; then reason=$(head -1 $d/bails | cut -f1)
elif [ $ts -eq 0 ] && [ -f $d/tape.o ] && grep -q -a 'buster tape' $d/tape.o; then tape=1
else reason="(not tried, or failed $ts)"; fi
printf '%s\t%s\t%s\t%s\t%s\n' "$f" "$fs" "$fb" "$tape" "$reason"
rm -rf $d
