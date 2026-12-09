#!/bin/sh
# usage: sh define-trailing-backslash.sh [compiler]   (run in this directory)
# A -D value that ends in a backslash swallows the next -D on the tape path.
B=${1:-../../compiler-release}
T=$(mktemp -d)
cat > $T/t.c <<'EOT'
int printf(const char *, ...);
#ifdef X
#define HAVE_X 1
#else
#define HAVE_X 0
#endif
int main(void) { printf("X defined: %d\n", HAVE_X); return 0; }
EOT
BUSTER_TEST_TAPE_BAILS=$T/bails $B -c '-DY=a\' -DX=1 $T/t.c -o $T/t.o; echo "tape rc=$? bails=[$(cat $T/bails 2>/dev/null)]"
$B -c --no-tape '-DY=a\' -DX=1 $T/t.c -o $T/n.o; echo "no-tape rc=$?"
clang -c '-DY=a\' -DX=1 $T/t.c -o $T/c.o; echo "clang rc=$?"
for o in t n c; do clang $T/$o.o -o $T/$o.exe && echo "$o: $($T/$o.exe)"; done
rm -rf $T
