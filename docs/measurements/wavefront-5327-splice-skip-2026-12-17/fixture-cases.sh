# prints per case: clang value, base value, new value
S=/tmp/claude-0/s/227803664316/scratchpad/t
val(){ # compiler file
  $1 -c -w $2 -o $S/x.o 2>/dev/null || { echo ERR; return; }
  nm $S/x.o | grep -q sentinel_after || { echo SWALLOW; return; }
  n=$(basename $2 .c); n=${n%_crlf}
  printf '#include <stdio.h>\nint sk_%s(void);\nint main(void){printf("%%d",sk_%s());return 0;}\n' $n $n > $S/xm.c
  clang -w $S/xm.c $S/x.o -o $S/x 2>/dev/null && $S/x || echo LINK
}
for f in $S/cases/*.c; do
  c=$(val clang $f); b=$(val /home/user/buster/build/buster-wf-cc.base $f); w=$(val /home/user/buster/build/buster-wf-cc $f)
  echo "$(basename $f .c) clang=$c base=$b new=$w $([ "$c" = "$w" ] || echo MISMATCH) $([ "$c" = "$b" ] || echo base-wrong)"
done
