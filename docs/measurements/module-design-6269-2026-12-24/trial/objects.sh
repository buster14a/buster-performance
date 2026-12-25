#!/bin/bash
# objects.sh REF NEW FLAGS...: both compile every unit; names those whose object, messages or status differ
R=$1; N=$2; shift 2; W=$(mktemp -d); I=/work/wf-inputs; export R N W; export F="$*"
one() { u=$1; k=$(echo "$u" | md5sum | cut -c1-12); d=$(dirname $u); inc="-I$d"; case $u in *raddebugger*) inc="-I/work/wf-inputs/raddebugger/src -I/work/wf-inputs/raddebugger/local";; esac
  timeout 60 $R $F $inc -c $u -o $W/$k.a.o > $W/$k.a.txt 2>&1; a=$?; timeout 60 $N $F $inc -c $u -o $W/$k.b.o > $W/$k.b.txt 2>&1; b=$?
  sed -i 's/buster-[a-z-]*modules/X/g; s/buster-wf-[a-z]*/X/g' $W/$k.a.txt $W/$k.b.txt
  if [ $a != $b ]; then echo "DIFF status $a $b $u"; elif [ $a = 0 ] && ! cmp -s $W/$k.a.o $W/$k.b.o; then echo "DIFF object $u"; elif ! cmp -s $W/$k.a.txt $W/$k.b.txt; then echo "DIFF message $u"; else echo "same $a"; fi; rm -f $W/$k.*; }
export -f one
{ ls /work/buster/tests/wavefront/values/*.c /work/buster/tests/wavefront/*.c $I/c-testsuite/tests/single-exec/*.c $I/lua/*.c 2>/dev/null; find $I/corpus -name 'sqlite3.c' -o -name 'shell.c' | head -2; find $I/raddebugger/src -name '*_main.c' | head -30; find $I/corpus -path '*musl*' -name '*.c' | head -400; } | sort -u | xargs -P 4 -I{} bash -c 'one {}' | sort | uniq -c | sort -rn | head -12; rm -rf $W
