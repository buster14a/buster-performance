#!/bin/bash
D=$1; H=$(cd $(dirname $0) && pwd); W=/dev/shm/claude-6319-pl; rm -rf $W; mkdir -p $W/o; cd $W/o
mapfile -t L < <(sed "s#INP#$D/wavefront-inputs#g" $H/lua.args); SQ=$(find $D/wavefront-inputs/ -name sqlite3.c | head -1); SH=$(dirname $SQ)/shell.c
one() { n=$1; reps=$2; shift 2; P=(); for a in base.0 new.hot new.old new.decl base.1 new.hot2 new.clo new.jumps; do P+=($a $H/bin/$a -w "$@" :::); done; unset 'P[-1]'
  $H/wf_bench --cpu 2 --reps $reps --bytes 1000000 --raw $H/$n.raw --pair --repeat 3 --copies 4 --copy-dir $W -- "${P[@]}" > $H/$n.txt 2>&1; echo "$n exit $?"; }
one lua 28 "${L[@]}"; one shell 22 -I$(dirname $SQ) -c $SH -o $W/o/h.o; one sqlite 14 -I$(dirname $SQ) -c $SQ -o $W/o/s.o
rm -rf $W
