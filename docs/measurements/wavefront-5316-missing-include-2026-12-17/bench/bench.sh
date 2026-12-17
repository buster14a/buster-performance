#!/bin/sh
# bench.sh UNIT REPS: wf_bench --pair over base/head x three placements. UNIT is sqlite, hdrs or musl.
R=~/buster-fast-bench/5325-claude
O=$R/bench/bin
L=$R/bench/logs
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
W=/dev/shm/5325-claude-bench
mkdir -p $L $W
cd $W
unit=$1; reps=$2
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
args=""
bytes=""
case $unit in
  sqlite) bytes="--bytes 9507037" ;;
  musl) files=$(cat ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list | tr '\n' ' ') ;;
esac
set --
for arm in base head; do
  for pad in 64 1040 2600; do
    [ $# -gt 0 ] && set -- "$@" :::
    case $unit in
      sqlite) set -- "$@" $arm-p$pad $O/cc-$arm-p$pad -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o $W/$arm-p$pad.o ;;
      hdrs) set -- "$@" $arm-p$pad $O/cc-$arm-p$pad -c -w $R/bench/hdrs.c -o $W/$arm-p$pad.o ;;
      musl) set -- "$@" $arm-p$pad $O/cc-$arm-p$pad $MUSL -c $files ;;
    esac
  done
done
$O/wf_bench --reps $reps $bytes --raw $L/$unit.raw --pair -- "$@" > $L/$unit.log 2>&1
rc=$?
tail -30 $L/$unit.log
exit $rc
