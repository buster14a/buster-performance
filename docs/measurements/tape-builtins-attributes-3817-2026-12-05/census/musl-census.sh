#!/bin/bash
# musl-census.sh COMPILER LOG [PRETEND]: each unit of musl.units by a plain -c; the tape bails log.
S=$WORK
C=$CORPUS; MUSL=$C/libc/musl
B=$1; LOG=$2; P=$3
rm -f $LOG; touch $LOG
F=$(cat $S/musl.flags)
cd $S/musl-out
xargs -P 4 -I{} sh -c "BUSTER_CENSUS_PRETEND=$P BUSTER_TEST_TAPE_BAILS=$LOG $B $F -c $MUSL/{} -o \$(echo {} | tr / _).o > /dev/null 2>&1 || echo 'FAILED {}'" < $S/musl.units
