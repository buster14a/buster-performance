#!/bin/bash
# run.sh SEED N HOW: HOW compiles the changed copies: O0, O1, cc or opt
S=/tmp/claude-0/s/784911910304/scratchpad; D=$S/t/fz5/$1.$3; mkdir -p $D; python3 $S/t/fz5/gen.py $1 $2 $D || exit 1
case $3 in O0) C="clang -O0";; O1) C="clang -O1 -fno-strict-aliasing -fno-vectorize -fno-slp-vectorize -fno-optimize-sibling-calls";; O2) C="clang -O2 -fno-strict-aliasing -fno-vectorize -fno-slp-vectorize -fno-optimize-sibling-calls";; cc) C=$S/bin/next-cc;; opt) C="$S/bin/next-opt -O2";; esac
printf '#!/bin/bash\nfor a in "$@"; do case $p in -o) o=$a;; esac; p=$a; done; exec %s -w -c %s/b.c -o $o\n' "$C" $D > $D/cc; chmod +x $D/cc
timeout 250 $S/bin/wf_equiv_final --cc $D/cc --all --jobs 1 --steps ${4:-300000} $D/a.c > $D/v.txt 2>&1
$D/cc -o $D/b.o && objcopy --prefix-symbols=m_ $D/b.o $D/m.o && clang -O0 -w -c -fsanitize=signed-integer-overflow,shift-exponent,integer-divide-by-zero,bool,array-bounds,float-cast-overflow,builtin -fsanitize-trap=all -fno-builtin $D/a.c -o $D/a.o && clang -O1 -w -fno-builtin $D/h.c $D/a.o $D/m.o -o $D/h || exit 1
P=$(grep -P "\t(proved|proved to 3 turns|wide)\t" $D/v.txt | grep -oP "\tf\K[0-9]+(?=\t)"); X=$(grep -P "\tdiffers\t" $D/v.txt | grep -oP "\tf\K[0-9]+(?=\t)")
P=$(python3 - $D "$P" <<'PY'
import re,sys
D,P=sys.argv[1],sys.argv[2].split()
bad=set(re.findall(r"data ([nt]\d+)\tdiffers",open(D+"/v.txt").read()))
body=dict((m.group(1),m.group(0)) for m in re.finditer(r"^[\w ]+ f(\d+)\(.*?^}",open(D+"/a.c").read(),re.S|re.M))
print(" ".join(p for p in P if not any(re.search(b+r"\b",body[p]) for b in bad)))
PY
)
timeout 200 $D/h 20000 $P > $D/p.txt; timeout 200 $D/h 20000 $X > $D/x.txt
echo "$1 $3: $(echo $P | wc -w) proved, of these $(awk '$3==1' $D/p.txt | wc -l) differ when run; $(echo $X | wc -w) differ, of these $(awk '$3==0' $D/x.txt | wc -l) not seen when run; $(grep -cP '\torder\t' $D/v.txt) order, $(grep -cP '\tundecided\t' $D/v.txt) undecided"
awk '$3==1{print "WRONG PROOF: f"$1}' $D/p.txt
