#!/bin/bash
# exc.sh LD OUTDIR: exceptions through pooled frames in a PIE, a position-dependent executable, a shared library and a static executable, on 1 and 4 lanes;
# an output written in order (a FIFO) against the file; and the map's sizes.
L=$1; W=$2; mkdir -p $W; cd $W || exit 1
G=/usr/lib/gcc/x86_64-linux-gnu/13; C=/usr/lib/x86_64-linux-gnu; D="-dynamic-linker /lib64/ld-linux-x86-64.so.2"; F=/tmp/claude-0/s/830749957746/scratchpad/frames.py
bad=0; check() { if [ "$2" = "$3" ]; then echo "ok    $1: $3"; else echo "WRONG $1: $3, not $2"; bad=$((bad+1)); fi; }
for i in 1 2 3; do cat > x$i.cpp <<X
#include <string>
extern "C" int thrower(int);
struct T$i { int* n; ~T$i() { *n += 100; } };
extern "C" int a$i(int x, int* n) { T$i t{n}; volatile int y = x; std::string s(40, 'x'); return thrower(y) + (int)s.size(); }
extern "C" int b$i(int x) { try { return thrower(x); } catch (const char*) { return -1; } }
X
clang++ -O2 -fPIC -c x$i.cpp & g++ -O2 -fPIC -c x$i.cpp -o g$i.o & done
cat > t.cpp <<'X'
#include <cstdio>
extern "C" { int a1(int,int*); int a2(int,int*); int a3(int,int*); int b1(int); int thrower(int x) { if (x) throw x; return 0; } }
int main() { int n = 0; try { a1(1,&n); } catch (int) { n += 1; } try { a2(2,&n); } catch (int) { n += 2; } try { a3(3,&n); } catch (int) { n += 4; } try { b1(1); } catch (int) { n += 8; } std::printf("caught %d of 315\n", n); return n != 315; }
X
clang++ -O2 -fPIC -c t.cpp & clang++ -O2 -fno-pic -no-pie -c t.cpp -o tn.o & wait
export LD_LIBRARY_PATH=.
for o in "x1.o x2.o x3.o" "g1.o g2.o g3.o" "x1.o g2.o x3.o g1.o"; do case "$o" in *"x1.o g2"*) o="x1.o g2.o x3.o";; esac
  k=$(echo $o | tr -d ' .'); for n in 1 4; do
  pie="-pie --eh-frame-hdr $D $C/Scrt1.o $C/crti.o $G/crtbeginS.o $o t.o -L$G -L$C -lstdc++ -lm -lgcc_s -lgcc -lc $G/crtendS.o $C/crtn.o"
  $L --lanes $n $pie -o pie0 && $L --lanes $n --dedup-unwind $pie -o pie && check "$k PIE lanes $n" "caught 315 of 315" "$(./pie 2>&1)"; python3 $F pie0 pie
  nop="-no-pie --eh-frame-hdr $D $C/crt1.o $C/crti.o $G/crtbegin.o $o tn.o -L$G -L$C -lstdc++ -lm -lgcc_s -lgcc -lc $G/crtend.o $C/crtn.o"
  $L --lanes $n $nop -o nop0 && $L --lanes $n --dedup-unwind $nop -o nop && check "$k position-dependent lanes $n" "caught 315 of 315" "$(./nop 2>&1)"; python3 $F nop0 nop
  sh="-shared --eh-frame-hdr $C/crti.o $G/crtbeginS.o $o -L$G -L$C -lstdc++ -lm -lgcc_s -lc $G/crtendS.o $C/crtn.o"
  $L --lanes $n $sh -o lib0.so && $L --lanes $n --dedup-unwind $sh -o libx.so && clang++ t.o ./libx.so -rdynamic -o shared && check "$k shared library lanes $n" "caught 315 of 315" "$(./shared 2>&1)"; python3 $F lib0.so libx.so
  ld.lld $sh -o lld.so; check "$k shared library's .eh_frame, LLD's size" "$(readelf -SW lld.so | sed -n 's/.* \.eh_frame *PROGBITS *[0-9a-f]* [0-9a-f]* \([0-9a-f]*\).*/\1/p')" "$(readelf -SW libx.so | sed -n 's/.* \.eh_frame *PROGBITS *[0-9a-f]* [0-9a-f]* \([0-9a-f]*\).*/\1/p')"
  st="-static --eh-frame-hdr $C/crt1.o $C/crti.o $G/crtbeginT.o $o t.o -L$G -L$C -lstdc++ -lm --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $C/crtn.o"
  $L --lanes $n $st -o st0 && $L --lanes $n --dedup-unwind $st -o st && check "$k static lanes $n" "caught 315 of 315" "$(./st 2>&1)"; python3 $F st0 st
  [ $n = 1 ] && cp st st1 || cmp st st1
  done; done
rm -f pipe; mkfifo pipe; cat pipe > ordered & $L --lanes 1 --dedup-unwind $pie -o pipe; wait; cmp pie ordered && echo "ok    an output written in order is the file"
$L --lanes 4 --dedup-unwind $st --print-map -o st2 > map; ld.lld $st -o st.lld; for x in st st.lld; do readelf -SW $x | grep ' .eh_frame '; done
python3 - <<'P'
import re
t=open('map').read().split('\n'); i=[k for k,l in enumerate(t) if l.startswith('.eh_frame ')][0]; size=int(t[i].split()[2],16); start=int(t[i].split()[1],16); s=0; at=start; ok=True
for l in t[i+1:]:
    if not l.startswith(' '): break
    a,n=int(l.split()[-2],16),int(l.split()[-1],16); ok&=(a==at); at=a+n
print('ok   ' if ok and at==start+size else 'WRONG','the map gives every .eh_frame input its place and kept size', hex(at), hex(start+size))
P
echo "$bad failures"
