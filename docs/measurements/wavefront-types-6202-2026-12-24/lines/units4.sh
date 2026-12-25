#!/bin/bash
# units.sh TAG DRIVER CORPUS [EVERY]: steps through every EVERY-th unit of musl, or all of lua or ctest, in one process; TAG-CORPUS.txt(.lines)
S=/tmp/claude-0/s/828884553907/scratchpad; I=/home/user/wf-inputs; C=$I/corpus; t=$1; d=$2; u=$3; n=${4:-14}; w=/dev/shm/stv-$t-$u; mkdir -p $w; cd $w
a=$(nm $d | awk '/ wf_compile_unit_pooled_ex$/{print $1}'); o=$S/step/v-$t-$u.txt; rm -f $o $o.lines
fl=; case $d in *wf-opt) fl=-O2;; esac
case $u in
 musl) mapfile -t f < <( { ls $C/libc/musl/src/*/x86_64/*.c; ls $C/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++' | awk -v n=$n 'NR%n==5')
  $S/step/step4 $o $a $d $fl -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${f[@]}";;
 lua) mapfile -t f < <(ls $I/lua/src/*.c | grep -v /luac.c | awk -v n=$n 'NR%n==1'); $S/step/step4 $o $a $d $fl -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${f[@]}";;
 ctest) mapfile -t f < <(ls $I/c-testsuite/tests/single-exec/*.c | awk -v n=$n 'NR%n==1'); $S/step/step4 $o $a $d $fl -w -c "${f[@]}";;
esac 2> $S/step/v-$t-$u.log; echo "$t $u $(tail -1 $S/step/v-$t-$u.log)"
