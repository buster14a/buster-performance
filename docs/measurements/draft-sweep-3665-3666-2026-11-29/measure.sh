#!/bin/bash
D=~/buster-fast-bench/drafts-claude-13zbaj
cd $D
export EXCLUSIVE_OWNER=claude-13zbaj EXCLUSIVE_TITLE="Draft PR sweep: #3665 #3666" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3666
X=~/buster-fast-bench/exclusive.sh
SQL=~/buster-fast-bench/2808-claude/corpus/sqlite3.c
LUA=~/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src
mkdir -p out/tests out/time out/obj
# copies so a rebuild can't change them
for b in main pr3665 pr3666; do cp $b/build/compiler $D/out/compiler-$b; done
# --- tests
for t in "test-executable" "test-link" "test-bind --cross-check" "test-import --cross-check" "test-dynamic --cross-check" "test-static --cross-check" "test-check-units"; do
  (cd pr3665 && $X ./build/compiler $t > ../out/tests/3665-${t%% *}.log 2>&1; echo "3665 $t exit $?" >> ../out/tests/status)
done
(cd pr3666 && $X ./build/compiler test-direct > ../out/tests/3666-test-direct.log 2>&1; echo "3666 test-direct exit $?" >> ../out/tests/status)
(cd main && $X ./build/compiler test-direct > ../out/tests/main-test-direct.log 2>&1; echo "main test-direct exit $?" >> ../out/tests/status)
# --- objects: sqlite3.c and Lua, main vs pr3666
for b in main pr3666; do
  mkdir -p out/obj/$b
  $X bash -c "$D/out/compiler-$b -c $SQL -o $D/out/obj/$b/sqlite3.o; for f in $LUA/*.c; do $D/out/compiler-$b -c \$f -o $D/out/obj/$b/\$(basename \$f .c).o; done" > out/obj/$b.log 2>&1
done
(cd out/obj && for f in main/*.o; do cmp -s $f pr3666/$(basename $f) && echo "same $(basename $f)" || echo "DIFF $(basename $f)"; done > cmp.txt; readelf -p .comment main/sqlite3.o | grep buster > sqlite-comment.txt)
# --- timing 3666: sqlite3.c -c and all Lua files, 5 alternating rounds
cat > out/lua.sh <<L
#!/bin/bash
for f in $LUA/*.c; do "\$1" -c \$f -o /tmp/claude13zbaj-lua.o; done
L
chmod +x out/lua.sh
for r in 1 2 3 4 5; do for b in main pr3666; do
  $X taskset -c 2 perf stat -x, -e task-clock,cycles:u,instructions:u -r 20 $D/out/compiler-$b -c $SQL -o /tmp/claude13zbaj-sql.o 2> out/time/sql-$b-$r.csv
  $X taskset -c 2 perf stat -x, -e task-clock,cycles:u,instructions:u -r 10 $D/out/lua.sh $D/out/compiler-$b 2> out/time/lua-$b-$r.csv
done; done
# --- timing 3665: direct link and executable writes, 3 alternating rounds
for r in 1 2 3; do for b in main pr3665; do
  (cd $b && $X $D/out/compiler-$b benchmark-executable --only links > $D/out/time/exe-$b-$r.txt 2>&1)
  (cd $b && $X $D/out/compiler-$b benchmark-link --only direct > $D/out/time/link-$b-$r.txt 2>&1)
done; done
echo ALLDONE >> out/tests/status
