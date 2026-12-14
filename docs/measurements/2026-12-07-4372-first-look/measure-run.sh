#!/bin/sh
# Runs on benchpress. Every build, test and timing goes through exclusive.sh, one run per call.
set -u
export EXCLUSIVE_OWNER=claude-4372
export EXCLUSIVE_TITLE='#4372 first-look shortcut'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4372
X=$HOME/buster-fast-bench/exclusive.sh
BASE=$HOME/buster-fast-bench/4372-claude-first-look-base
FIX=$HOME/buster-fast-bench/4372-claude-first-look-fixed
W=$HOME/buster-fast-bench/4372-first-look-work
mkdir -p $W && cd $W
if [ ! -d $FIX/.git ]; then git clone -q https://github.com/buster14a/buster.git $FIX || exit 1; fi
git -C $FIX fetch -q origin claude/tape-first-look-4372 && git -C $FIX checkout -q b18c17fbc && git -C $FIX log --oneline -1
cd $FIX && $X timeout -k 5 1400 ./build.sh --config Release > build.log 2>&1; echo "fixed build exit $?"
cd $W
python3 -c 'print("void f(char* p, const char* q, int* a, int n)\n{\n    int i = 0;\n" + "    *p = *q++;\n    a[i] = n--;\n"*40000 + "}")' > unit-a.c
python3 -c 'print("void f(char* p, const char* q, int* a, int n)\n{\n    int i = 0;\n" + "    *p++ = *q++;\n    a[i++] = n--;\n"*40000 + "}")' > unit-b.c
echo "== tests (fixed)"
cd $FIX && $X timeout -k 5 900 ./build/compiler test-tape > $W/test-tape-fixed.txt 2>&1; echo "test-tape exit $?"
cd $FIX && $X timeout -k 5 1500 ./build/compiler test-checker-driver --quiet-roots-only --executable ./build/compiler > $W/checker-quiet-fixed.txt 2>&1; echo "checker quiet-roots exit $?"
cd $W
for who in base fixed; do
  if [ $who = base ]; then C=$BASE/build/compiler; else C=$FIX/build/compiler; fi
  for u in a b; do
    $X timeout -k 5 600 $W/../inner.sh $C -c unit-$u.c -o out-$who-$u.o > /dev/null 2> err-$who-$u.txt; echo "$who $u compile exit $?"
    $X timeout -k 5 900 perf stat -r 5 -e cycles:u,instructions:u -o stat-$who-$u.txt -- $C -c unit-$u.c -o out-$who-$u.o
    $X timeout -k 5 900 perf record -q -e cycles:u -o rec-$who-$u.data -- $C -c unit-$u.c -o out-$who-$u.o
    perf report -i rec-$who-$u.data --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -15 > report-$who-$u.txt
  done
done
echo MEASURED
