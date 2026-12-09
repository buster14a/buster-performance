#!/bin/bash
# The tape path rewrites an existing output file in place (same inode); --no-tape and clang replace it.
B=${B:-/home/user/buster/build/tapehunt/compiler-release}
d=$(mktemp -d); cd $d
echo 'int v1(void){ return 1; }' > v1.c; echo 'int v2(void){ return 2; }' > v2.c
for v in "" "--no-tape"; do rm -f x.o saved.o; $B -c $v v1.c -o x.o; ln x.o saved.o; $B -c $v v2.c -o x.o
  echo "[buster $v] saved.o now defines: $(nm saved.o | tr '\n' ' ') (links of x.o: $(stat -c %h x.o))"; done
rm -f x.o saved.o; clang -c v1.c -o x.o; ln x.o saved.o; clang -c v2.c -o x.o; echo "[clang] saved.o now defines: $(nm saved.o | tr '\n' ' ') (links of x.o: $(stat -c %h x.o))"
for v in "" "--no-tape"; do cp v1.c src.c; ln -f src.c out.o; $B -c $v src.c -o out.o; echo "[buster $v] rc=$? src.c is now: $(file -b src.c | cut -c1-30)"; rm -f src.c out.o; done
cp v1.c src.c; ln -f src.c out.o; clang -c src.c -o out.o; echo "[clang] rc=$? src.c is now: $(file -b src.c | cut -c1-30)"
