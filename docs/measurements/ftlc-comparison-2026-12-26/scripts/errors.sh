#!/bin/bash
# buster's errors.txt: NAME|MESSAGE|KNOWN|UNIT, each unit breaks a C17 constraint. Which compilers refuse it (exit != 0)?
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; O=$1; L=$2; mkdir -p $O
one() { f=$1; n=$(basename $f .c); d=$O/$n; r="$n"
  clang -std=c17 -w -fsyntax-only $f > $d.clang 2>&1 && r="$r clang=accepts" || r="$r clang=refuses"
  clang -std=c17 -w -pedantic-errors -fsyntax-only $f > $d.clangp 2>&1 && r="$r clangp=accepts" || r="$r clangp=refuses"
  gcc-14 -std=c17 -w -fsyntax-only $f > $d.gcc 2>&1 && r="$r gcc=accepts" || r="$r gcc=refuses"
  timeout 20 $S/bin/ftlc -std=c17 -w -fsyntax-only $f > $d.ftlc 2>&1; e=$?; [ $e -eq 0 ] && r="$r ftlc=accepts" || r="$r ftlc=refuses$e"
  timeout 20 $B/buster-wf-cc -w -c $f -o $d.o > $d.b0 2>&1; e=$?; [ $e -eq 0 ] && r="$r buster0=accepts" || r="$r buster0=refuses"
  timeout 20 $B/buster-wf-opt --wf-opt -O2 -w -c $f -o $d.o > $d.b2 2>&1; e=$?; [ $e -eq 0 ] && r="$r buster2=accepts" || r="$r buster2=refuses"
  echo "$r"; }
export -f one; export S B O
python3 -I - "$L" $O <<'PY'
import sys, re
n = 0
for line in open(sys.argv[1], encoding='utf-8', errors='surrogateescape'):
    if line.startswith('#') or line.count('|') < 3: continue
    name, msg, known, unit = line.rstrip('\n').split('|', 3)
    unit = unit.replace('\\n', '\n') + '\n'
    open(f"{sys.argv[2]}/{name}.c", 'w', errors='surrogateescape').write(unit); n += 1
print("units", n)
PY
ls $O/*.c | xargs -P 4 -I{} bash -c 'one {}' > $O/results.txt
for c in clang clangp gcc ftlc buster0 buster2; do echo "$c $(grep -oE " $c=[a-z]*" $O/results.txt | sort | uniq -c | tr '\n' ' ')"; done
echo "refused by clang and gcc: $(grep "clang=refuses" $O/results.txt | grep -c "gcc=refuses")"
for c in ftlc buster0 buster2; do echo "  of those accepted by $c: $(grep "clang=refuses" $O/results.txt | grep "gcc=refuses" | grep -c " $c=accepts")"; done
grep -c "ftlc=refuses4" $O/results.txt
