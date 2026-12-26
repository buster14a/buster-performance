#!/bin/bash
# For each fixture where ftlc differs from clang: lines that match neither clang -O0 nor gcc-14 -O0.
S=/tmp/claude-0/s/848372609276/scratchpad; V=/home/user/buster/tests/wavefront/values; O=$S/out/values; cd $O
for n in $(grep -E "ftlc-O0=(output|status)|ftlc-O3=(output|status)" results.txt | cut -d' ' -f1); do
  cd $O/$n
  g=built; gcc-14 -std=gnu17 -O0 -w -I$V $V/$n.c $V/${n}_main.c -o gccref -lm -lpthread > gccref.log 2>&1 || g=nogcc
  [ $g = built ] && timeout 20 ./gccref > gccref.out 2>&1
  python3 -I - "$n" "$g" <<'PY'
import sys
n, g = sys.argv[1], sys.argv[2]
rd = lambda p: open(p, 'rb').read().split(b'\n')
ref = rd('ref.out'); a = rd('ftlcO0.out')
gcc = rd('gccref.out') if g == 'built' else None
if len(ref) != len(a): print(f"{n}: line counts differ ({len(ref)} vs {len(a)}) gcc={g}"); sys.exit()
bad = [i for i in range(len(ref)) if ref[i] != a[i]]
neither = [i for i in bad if gcc is None or len(gcc) != len(ref) or gcc[i] != a[i]]
gd = sum(1 for i in range(len(ref)) if gcc and len(gcc)==len(ref) and gcc[i]!=ref[i])
print(f"{n}: differs from clang on {len(bad)}, from both on {len(neither)} (gcc={g}, gcc differs from clang on {gd})")
for i in neither[:3]:
    print("    clang:", ref[i][:150].decode('latin1')); print("    ftlc :", a[i][:150].decode('latin1'))
PY
done
