#!/bin/bash
# matrix.sh LD OUTDIR: --dedup-unwind beside --merge-strings and --no-eh-frame-hdr. Each pooled link against the same
# link without it: every FDE alike (frames.py), the same program output and exit status, and 1 and 4 lanes alike.
L=$1; W=$2; rm -rf $W; mkdir -p $W; cd $W || exit 1; E=/home/user/buster/build/5897/exc; F=/tmp/claude-0/s/830749957746/scratchpad/frames.py
G=/usr/lib/gcc/x86_64-linux-gnu/13; C=/usr/lib/x86_64-linux-gnu; D="-dynamic-linker /lib64/ld-linux-x86-64.so.2"; export LD_LIBRARY_PATH=.
cat > s1.c <<'X'
#include <stdio.h>
#include <string.h>
const char* const a[] = { "a shared literal of some length", "first only", "tail" }; const char* second(int);
int main(void) { int same = a[0] == second(0); int equal = !strcmp(a[0], second(0)) && !strcmp(second(1), "second only"); printf("%s %d\n", second(1), equal); return equal ? 40 + same : 1; }
X
cat > s2.c <<'X'
const char* const b[] = { "a shared literal of some length", "second only", "tail" }; const char* second(int i) { return b[i]; }
X
clang -O2 -fno-pic -c s1.c & clang -O2 -fno-pic -c s2.c & wait
X="-L$G -L$C -lstdc++ -lm"; P="$E/x1.o $E/g2.o $E/x3.o"
pie="-pie $D $C/Scrt1.o $C/crti.o $G/crtbeginS.o $P $E/t.o $X -lgcc_s -lgcc -lc $G/crtendS.o $C/crtn.o"
sta="-static $C/crt1.o $C/crti.o $G/crtbeginT.o $P $E/t.o $X --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $C/crtn.o"
str="-static $C/crt1.o $C/crti.o $G/crtbeginT.o s1.o s2.o -L$G -L$C --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $C/crtn.o"
dyn="-no-pie $D $C/crt1.o $C/crti.o $G/crtbegin.o s1.o s2.o -L$G -L$C -lgcc -lc $G/crtend.o $C/crtn.o"
one() { local n=$1 v=$2 l=$3; shift 3; $L $l $v "$@" -o $n.plain 2> $n.e0; local r0=$?; $L $l $v --dedup-unwind --lanes 1 "$@" -o $n.pool 2> $n.e1; local r1=$?; $L $l $v --dedup-unwind --lanes 4 "$@" -o $n.pool4 2>/dev/null
  if [ $r0 != 0 ] || [ $r1 != 0 ]; then echo "WRONG $n links: $r0 $r1 $(head -1 $n.e1)"; return; fi
  ./$n.plain > $n.o0 2>&1; local s0=$?; ./$n.pool > $n.o1 2>&1; local s1=$?; local lanes=differ; cmp -s $n.pool $n.pool4 && lanes=alike; local runs=DIFFER; cmp -s $n.o0 $n.o1 && [ $s0 = $s1 ] && runs="alike (exit $s0: $(head -c 40 $n.o0 | tr '\n' ' '))"
  local h; h=$(readelf -SW $n.pool | grep -c eh_frame_hdr); echo "$(python3 $F $n.plain $n.pool | tail -1) | header sections $h | lanes $lanes | runs $runs | $n"; }
for v in none merge; do m=; [ $v = merge ] && m=--merge-strings; for h in hdr nohdr; do e=--eh-frame-hdr; [ $h = nohdr ] && e=--no-eh-frame-hdr
  one pie-$v-$h "$m" $e $pie & one static-$v-$h "$m" $e $sta & one strings-$v-$h "$m" $e $str & one dynamic-$v-$h "$m" $e $dyn & wait; done; done
