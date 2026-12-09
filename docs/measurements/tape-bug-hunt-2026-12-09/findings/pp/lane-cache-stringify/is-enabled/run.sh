#!/bin/sh
# Run from this directory. Prints the multi-unit result, then the single-unit, --no-tape and clang results.
C=${C:-../../../../compiler-release}
T=$(mktemp -d)
B=$T/bails
BUSTER_TEST_TAPE_BAILS=$B $C -c -w --lanes 1 a.c b.c main.c; echo "multi (--lanes 1) rc=$? bails: $(cat $B 2>/dev/null | wc -l)"
mkdir -p $T/m && mv a.o b.o main.o $T/m/ && $C $T/m/a.o $T/m/b.o $T/m/main.o -o $T/m.exe && echo "multi:   $($T/m.exe)"
mkdir -p $T/s && for u in a b main; do $C -c -w $u.c -o $T/s/$u.o; done && $C $T/s/a.o $T/s/b.o $T/s/main.o -o $T/s.exe && echo "singles: $($T/s.exe)"
mkdir -p $T/n && $C --no-tape -c -w a.c b.c main.c && mv a.o b.o main.o $T/n/ && $C $T/n/a.o $T/n/b.o $T/n/main.o -o $T/n.exe && echo "no-tape multi: $($T/n.exe)"
clang -w -O0 a.c b.c main.c -o $T/c0.exe && echo "clang -O0: $($T/c0.exe)"
clang -w -O2 a.c b.c main.c -o $T/c2.exe && echo "clang -O2: $($T/c2.exe)"
for u in a b main; do cmp -s $T/m/$u.o $T/s/$u.o && echo "$u.o: same as single" || echo "$u.o: DIFFERS from its single compile"; done
n=0; for i in 1 2 3 4 5 6 7 8 9 10; do $C -c -w a.c b.c main.c && cmp -s a.o $T/s/a.o || n=$((n+1)); done; rm -f a.o b.o main.o
echo "default lanes: a.o differs from its single compile in $n of 10 runs"
rm -rf $T
