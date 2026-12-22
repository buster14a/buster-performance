#!/bin/bash
# vfz.sh DRIVER FIRST COUNT [FLAGS]: programs of vgen.py with clang and with DRIVER, and with one file of each of gcc and DRIVER
# where gcc agrees with clang and -O0's code crosses. FLAGS go to DRIVER.
D=$1; first=$2; n=$3; shift 3; S=/tmp/claude-0/s/624688678718/scratchpad/v; X="$*"
one() { s=$1; W=$S/fz/$s; mkdir -p $W; cd $W; python3 $S/${GEN:-vgen.py} $s . || { echo "$s GEN"; return; }
  C="-w -O0 -fwrapv $CX"
  clang $C -c a.c -o a.c.o 2>c.err && clang $C -c b.c -o b.c.o 2>>c.err && clang a.c.o b.c.o -o cc && ./cc > cc.txt || { echo "$s CLANG $(grep -m1 error c.err | cut -c1-150)"; return; }
  for u in a b; do $D -O2 --opt-verify --opt-report -fwrapv $X -c $u.c -o $u.o 2>$u.rep || { echo "$s OURS $u $(grep -m1 -i error $u.rep | cut -c1-150)"; return; }; done
  back=$(cat a.rep b.rep | grep -c "takes -O0"); r=ok
  clang a.o b.o -o x && timeout 10 ./x > x.txt 2>&1; cmp -s cc.txt x.txt || r=WRONG
  for u in a b; do $D -w -fwrapv $X -c $u.c -o ${u}0.o 2>/dev/null; done
  for p in "a.o b0.o" "a0.o b.o"; do clang $p -o x && timeout 10 ./x > x.txt 2>&1; cmp -s cc.txt x.txt || r="MIXED[$p]"; done
  if [ -z "$NOCROSS" ] && gcc $C -Wno-psabi -c a.c -o a.g.o 2>g.err && gcc $C -Wno-psabi -c b.c -o b.g.o 2>>g.err && gcc a.g.o b.g.o -o gg && ./gg > gg.txt && cmp -s cc.txt gg.txt; then
    for u in a b; do $D -w -fwrapv $X -c $u.c -o ${u}0.o 2>/dev/null; done
    for p in "a.g.o b" "b.g.o a"; do set -- $p; clang $1 $2.0.o -o x0 2>/dev/null; clang $1 ${2}0.o -o x0 2>/dev/null; timeout 10 ./x0 > x0.txt 2>&1
      if cmp -s cc.txt x0.txt; then r=$r+; clang $1 $2.o -o x && timeout 10 ./x > x.txt 2>&1; cmp -s cc.txt x.txt || r="$r CROSS[$p]"; fi; done; fi
  case "$r" in ok*) [ $back = 0 ] && [[ "$r" != *CROSS* ]] && rm -rf $W;; esac; echo "$s $r back=$back"; }
export -f one; export D S X
seq $first $((first+n-1)) | xargs -P 4 -I{} bash -c 'one {} 2>/dev/null' > $S/fz.log 2>/dev/null
awk '{print $2, $3}' $S/fz.log | sed 's/ [a-z]$//' | sort | uniq -c; grep -v " ok+* back=0" $S/fz.log | cut -c1-190 | head -${SHOW:-12}
