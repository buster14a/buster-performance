#!/bin/bash
# runcheck.sh LIST: each unit by the tape path (-c) and by clang -O0, linked and run; differing outputs reported.
S=/tmp/claude-0/s/157741527258/scratchpad; R=$S/run; B=/home/user/buster
pass=0; fail=0; skip=0
while read f; do
  n=$(echo $f | tr / _)
  rm -f $R/$n.t.o $R/$n.c.o
  (cd $B && BUSTER_TEST_TAPE_BAILS=$R/$n.bails ./build/compiler -c $f -o $R/$n.t.o 2>/dev/null) || { skip=$((skip+1)); echo "SKIP(compile) $f"; continue; }
  if [ -s $R/$n.bails ]; then echo "LEFT $f: $(cat $R/$n.bails)"; rm -f $R/$n.bails; skip=$((skip+1)); continue; fi
  clang -O0 -c -w $B/$f -o $R/$n.c.o 2>/dev/null || { skip=$((skip+1)); echo "SKIP(clang) $f"; continue; }
  if nm $R/$n.t.o | grep -q " T main$"; then extra=""; else extra=$R/harness.c; fi
  clang -w $R/$n.t.o $extra -o $R/$n.t -lm 2>/dev/null && clang -w $R/$n.c.o $extra -o $R/$n.c -lm 2>/dev/null || { skip=$((skip+1)); echo "SKIP(link) $f"; continue; }
  a=$(timeout 10 $R/$n.t 2>&1; echo "exit=$?"); b=$(timeout 10 $R/$n.c 2>&1; echo "exit=$?")
  if [ "$a" == "$b" ]; then pass=$((pass+1)); else fail=$((fail+1)); echo "DIFF $f"; diff <(echo "$b") <(echo "$a") | head -6; fi
done < "$1"
echo "pass=$pass fail=$fail skip=$skip"
