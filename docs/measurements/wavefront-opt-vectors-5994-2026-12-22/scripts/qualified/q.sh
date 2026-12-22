# q.sh DRIVER: the two units from clang -O0, gcc -O1, DRIVER optimized and DRIVER's -O0, in every pairing
cd /tmp/claude-0/s/624688678718/scratchpad/v/pw; rm -f ?a.o ?b.o q??.txt
for f in a b; do clang -w -O0 -c qual_$f.c -o c$f.o; gcc -w -O1 -Wno-psabi -c qual_$f.c -o g$f.o; $1 -O2 --opt-strict --opt-verify -w -c qual_$f.c -o o$f.o; $1 -w -c qual_$f.c -o z$f.o; done
for x in c g o z; do for y in c g o z; do clang ${x}a.o ${y}b.o -o q 2>&1 | head -2; ./q > q$x$y.txt; echo "$x$y $? $(cmp -s qcc.txt q$x$y.txt && echo same || echo DIFF)"; done; done | tr '\n' ';'; echo; tr '\n' ' ' < qcc.txt; echo; paste -d' ' qcc.txt qoo.txt | awk '$1!=$2'
