#!/bin/bash
# compare.sh CLANG_BUILD TAPE_BUILD: the RAD Debugger's programs built by clang (build.sh) and by the tape path
# (build-rad.sh) run on the same inputs in the same directory; each output compared byte for byte.
# CLANG_BUILD: raddebugger/build (radbin, radlink, raddbg, metagen); TAPE_BUILD: build-rad.sh's directory.
set -u
C=$1; T=$2; W=$(mktemp -d); cd "$W"
same() { cmp -s "$1" "$2" && echo "IDENTICAL  $3 ($(stat -c %s "$1") bytes)" || echo "DIFFERENT  $3"; }
# radbin: DWARF to RDI and Breakpad (the inputs: clang's own -g builds).
for input in radbin raddbg_server raddbg; do
  cp "$C/$input" in_$input
  for v in clang tape; do b=$([ $v = clang ] && echo "$C/radbin" || echo "$T/radbin"); "$b" --rdi in_$input --out:$v-$input.rdi > /dev/null 2>&1; done
  same clang-$input.rdi tape-$input.rdi "radbin --rdi $input"
done
for v in clang tape; do b=$([ $v = clang ] && echo "$C/radbin" || echo "$T/radbin"); "$b" --breakpad in_raddbg_server --out:$v.sym > /dev/null 2>&1; done
same clang.sym tape.sym "radbin --breakpad raddbg_server"
# raddbg --bin: the debugger's own copy of the converters.
for v in clang tape; do b=$([ $v = clang ] && echo "$C/raddbg" || echo "$T/raddbg"); "$b" --bin --rdi in_raddbg_server --out:dbg-$v.rdi > /dev/null 2>&1; done
same dbg-clang.rdi dbg-tape.rdi "raddbg --bin --rdi raddbg_server"
# radlink: a seven-object Windows program (made by clang for x86_64-pc-windows-msvc), its PE, PDB and RDI; radbin's
# conversion of that PDB.
python3 - <<'PY'
import random
random.seed(7)
for f in range(6):
    out=[f'struct S{f} {{ int a; long long b; double c; char name[16]; struct S{f} *next; }};']
    out.append(f'static const char* strs{f}[] = {{ ' + ', '.join(f'"s{f}_{i}"' for i in range(40)) + ' };')
    for i in range(120):
        out.append(f'int f{f}_{i}(int x, struct S{f}* s) {{ int r = x * {random.randint(1,99)}; if (s) {{ s->a += r; s->c = s->b * 0.5 + x; }} for (int k = 0; k < (x & 7); k++) r ^= (int)strs{f}[(x + k) % 40][1] + k; return r + {i}; }}')
    out.append(f'int run{f}(int x) {{ struct S{f} s = {{0}}; int t = 0; ' + ' '.join(f't += f{f}_{i}(x + {i}, &s);' for i in range(120)) + ' return t + s.a; }')
    open(f'g{f}.c','w').write('\n'.join(out)+'\n')
open('gmain.c','w').write('\n'.join(['int run%d(int);'%f for f in range(6)]+['int mainCRTStartup(void) { int t = 0; ' + ' '.join(f't += run{f}(t);' for f in range(6)) + ' return t & 0xff; }'])+'\n')
open('sup.c','w').write('int _fltused = 0;\nvoid* memset(void* d, int c, unsigned long long n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }\n')
PY
for f in g0 g1 g2 g3 g4 g5 gmain sup; do clang --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector $f.c -o $f.obj; done
mkdir -p same
for v in clang tape; do
  b=$([ $v = clang ] && echo "$C/radlink" || echo "$T/radlink")
  (cd same && rm -f big.* && "$b" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG ../g0.obj ../g1.obj ../g2.obj ../g3.obj ../g4.obj ../g5.obj ../gmain.obj ../sup.obj /OUT:big.exe > /dev/null 2>&1 && for f in big.exe big.pdb big.rdi; do cp $f ../$v-$f; done)
done
for f in big.exe big.pdb big.rdi; do same clang-$f tape-$f "radlink $f"; done
for v in clang tape; do b=$([ $v = clang ] && echo "$C/radbin" || echo "$T/radbin"); "$b" --rdi clang-big.pdb --out:$v-pdb.rdi > /dev/null 2>&1; done
same clang-pdb.rdi tape-pdb.rdi "radbin --rdi of radlink's PDB"
# metagen: the generated files of two copies of the sources.
R=$(cd "$C/.." && pwd)
for v in clang tape; do mkdir -p mg-$v/build; cp -r "$R/src" mg-$v/src; find mg-$v/src -path '*/generated/*' -type f -delete; done
cp "$C/metagen" mg-clang/build/; cp "$T/metagen" mg-tape/build/
for v in clang tape; do (cd mg-$v/build && ./metagen > /dev/null 2>&1); done
diff -r mg-clang/src mg-tape/src > /dev/null && echo "IDENTICAL  metagen's $(find mg-tape/src -path '*/generated/*' -type f | wc -l) generated files" || echo "DIFFERENT  metagen"
# raddbg's window under Xvfb after 8 s (no target).
shot() { mkdir -p home-$2; HOME=$PWD/home-$2 xvfb-run -a -s "-screen 0 1280x720x24" bash -c "\"$1\" --user:$PWD/home-$2/u --project:$PWD/home-$2/p & pid=\$!; sleep 8; import -window root $2.png; kill \$pid"; }
shot "$C/raddbg" clang; shot "$T/raddbg" tape
echo "raddbg window: $(compare -metric AE clang.png tape.png diff.png 2>&1) pixels differ"
echo "scratch: $W"
