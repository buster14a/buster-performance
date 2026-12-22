D=$1; s=$2; b=fz/$s; python3 fz.py $s > $b.c
clang -w -O0 $b.c -o $b.c0 2>$b.err || { echo "$s clang refuses $(grep -m1 error $b.err)"; exit; }
timeout 60 ./$b.c0 > $b.o0
$D -c $b.c -o $b.obj 2>$b.err && gcc $b.obj -o $b.us 2>>$b.err || { echo "$s ours: $(head -1 $b.err)"; exit; }
timeout 60 ./$b.us > $b.o1; echo "$s diff $(diff $b.o0 $b.o1 | grep -c '^<') of $(wc -l < $b.o0)"; rm -f $b.c0 $b.us $b.obj
