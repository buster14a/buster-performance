#!/bin/bash
# gen-same.sh MODE FIRST DRIVER REFERENCE: 200 generated cases, compiled by both at -O2: the same object?
d=$S/gen2/$1-$2; mkdir -p $d; cd $d; timeout 60 $S/tools/wf_gen run --mode $1 --cases $2..$(($2+199)) --wf-cc $4 --wf-arg -O2 --no-shrink --jobs 1 --dir $d > log 2>&1
for f in $(find $d -name '*.c'); do $4 -O2 -w --opt-report -c $f -o m.o > m.log 2>&1; a=$?; $3 -O2 -w --opt-report -c $f -o n.o > n.log 2>&1; b=$?
if [ $a != $b ]; then echo "status $a/$b $1 $(basename $f): $(cat m.log n.log | grep fatal | head -1 | cut -c1-200)"; elif [ $a = 0 ] && ! cmp -s m.o n.o; then echo "object $1 $(basename $f) $2 $(grep -c "takes -O0" m.log)/$(grep -c "takes -O0" n.log) $(diff m.log n.log | grep "takes -O0" | head -2 | cut -c1-160 | tr "\n" ";")"; else echo "same $a $1"; fi; done
