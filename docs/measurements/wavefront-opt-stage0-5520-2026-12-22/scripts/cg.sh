#!/bin/bash
# cg.sh ARM PROGRAM DUMP: executed instructions by callgrind, on the baseline's own inputs
S=${WORK:?the work directory, with bin, obj, exe and cg}; W=${BUSTER:?a buster checkout}/tests/wavefront/lua; cd $S/cg; a=$1; n=$2
if [ $n = st25 ]; then c="$S/exe/$a.st.0 --size 25 --verify --testset main"; else c="$S/exe/$a.luafix $W/$n.lua"; fi
x="--callgrind-out-file=/dev/null"; [ $3 = 1 ] && x="--dump-instr=yes --dump-line=no --callgrind-out-file=$a.$n.out"
valgrind --tool=callgrind $x $c > $a.$n.txt 2> $a.$n.err; s=$?; echo "$a $n $(grep -oE 'Collected : [0-9]+' $a.$n.err | cut -d' ' -f3) exit $s $(md5sum < $a.$n.txt | cut -c1-8)" >> counts.txt
