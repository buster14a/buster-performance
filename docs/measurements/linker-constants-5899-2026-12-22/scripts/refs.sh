#!/bin/bash
# refs.sh LINKER: refs.py over buster's own objects and three libraries' objects linked whole, and the math functions' results
cd /home/user/buster/build/5899; L=$1; U=/usr/lib/x86_64-linux-gnu; G=/usr/lib/gcc/x86_64-linux-gnu/13
A="$(cat ../5898/line-self)"; $L $A -Map=r-d.map -o r-d 2>/dev/null; $L --merge-strings $A -Map=r-m.map -o r-m 2>/dev/null
echo "== buster's own objects"; python3 refs.py r-d r-m $(tr ' ' '\n' < ../5898/line-self | grep "\.o$")
for n in m cxx crypto; do O=$(ls -d x/$n/*); R="-static --eh-frame-hdr $U/crt1.o $U/crti.o $G/crtbeginT.o t/main.o $O --start-group $G/libstdc++.a $U/libm-2.39.a $U/libmvec.a $G/libgcc.a $G/libgcc_eh.a $U/libc.a --end-group $G/crtend.o $U/crtn.o"
[ $n = crypto ] && for z in $U/libz.a $U/libzstd.a; do [ -f $z ] && R="${R/--start-group/--start-group $z}"; done
$L $R -Map=w-$n-d.map -o w-$n-d > w-$n.log 2>&1 && $L --merge-strings $R -Map=w-$n-m.map -o w-$n-m >> w-$n.log 2>&1; echo "== $n: links $?"; ./w-$n-m; echo "runs $?"; python3 refs.py w-$n-d w-$n-m $O; done
R="-static --eh-frame-hdr $U/crt1.o $U/crti.o $G/crtbeginT.o t/math.o --start-group $U/libm-2.39.a $U/libmvec.a $G/libgcc.a $G/libgcc_eh.a $U/libc.a --end-group $G/crtend.o $U/crtn.o"
$L $R -o math-d && $L --merge-strings $R -o math-m && ./math-d > math-d.txt; ./math-m > math-m.txt; cmp math-d.txt math-m.txt && echo "== math: the same results, $(wc -l < math-m.txt) lines"
