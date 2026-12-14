#!/bin/bash
# The 9700X record of #4400: each measurement under the lock on its own.
set -uo pipefail
D=~/buster-fast-bench/4400-opencode
B=$D/buster/build/compiler
S=$D/inputs/sqlite3.c
L=$D/inputs/lua-5.4.8/src
R=$D/results
mkdir -p $R $D/tmp && cd $D/tmp
lock() { EXCLUSIVE_OWNER=opencode-4400 EXCLUSIVE_TITLE="tier1 sweeps step 0 (#4400)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4400 ~/buster-fast-bench/exclusive.sh "$@"; }
{ uname -a; git -C $D/buster rev-parse HEAD; sha256sum $B $S; cat /sys/kernel/mm/transparent_hugepage/enabled; } > $R/host.txt 2>&1
# 1. Whole compiles: user instructions and cycles, three runs each.
: > $R/counts.txt
for mode in "" "--no-tape" "--tier1 --tier1-passes=-inline" "--tier1"; do
  for run in 1 2 3; do
    lock perf stat -x, -e instructions:u,cycles:u -o $D/tmp/stat.txt taskset -c 2 $B $mode --lanes 1 -c $S -o x.o 2>> $R/busy.txt
    printf '%s\trun=%s\t%s\n' "${mode:-default}" $run "$(awk -F, '/instructions|cycles/ {printf "%s=%s ", $3, $1}' $D/tmp/stat.txt)" >> $R/counts.txt
  done
done
# 2. The pipeline by part, with the inlining and without; three runs each to see the counts' spread.
for run in 1 2 3; do
  lock taskset -c 2 $B --tier1 --tier1-work --lanes 1 -c $S -o x.o 2> $R/work-inline-$run.txt
  lock taskset -c 2 $B --tier1 --tier1-passes=-inline --tier1-work --lanes 1 -c $S -o x.o 2> $R/work-noinline-$run.txt
done
lock taskset -c 2 $B --tier1 --tier1-work --lanes 8 -c $S -o x8.o 2> $R/work-inline-8-lanes.txt
# 3. By function.
lock taskset -c 2 $B --tier1 --tier1-function-work --lanes 1 -c $S -o y.o 2> $R/function-work-inline.txt
lock taskset -c 2 $B --tier1 --tier1-passes=-inline --tier1-function-work --lanes 1 -c $S -o z.o 2> $R/function-work-noinline.txt
cmp x.o y.o > $R/objects.txt 2>&1 && echo "sqlite3.c: --tier1-work's and --tier1-function-work's objects are the same bytes" >> $R/objects.txt
lock taskset -c 2 $B --tier1 --lanes 1 -c $S -o plain.o 2>> $R/busy.txt
cmp plain.o y.o >> $R/objects.txt 2>&1 && echo "sqlite3.c: --tier1's object and --tier1-function-work's are the same bytes" >> $R/objects.txt
cmp plain.o x8.o >> $R/objects.txt 2>&1 && echo "sqlite3.c: one lane's object and eight lanes' with --tier1-work are the same bytes" >> $R/objects.txt
# 4. Lua's units, each a compile, in one hold.
cat > lua.sh <<EOS
#!/bin/bash
for f in $L/*.c; do taskset -c 2 $B --tier1 --tier1-function-work --lanes 1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w -c \$f -o lua.o 2>&1 | grep -E '^tier1-(function-)?work' | sed "s|^|\$(basename \$f)\t|"; done
EOS
chmod +x lua.sh
lock ./lua.sh > $R/function-work-lua.txt 2>> $R/busy.txt
# 5. The censuses.
lock taskset -c 2 $B measure-typed-streams -w $S > $R/census-sqlite.txt 2>> $R/busy.txt
lock taskset -c 2 $B measure-typed-streams -w --functions $S > $R/census-sqlite-functions.txt 2>> $R/busy.txt
lock taskset -c 2 $B measure-typed-streams -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $L/*.c > $R/census-lua.txt 2>> $R/busy.txt
# 6. Times: the house's measure-compile, the default compile against --no-tape and --tier1.
lock taskset -c 2 $B measure-compile --runs 11 --variant --no-tape --variant --tier1 -- --lanes 1 -c $S > $R/measure-compile.txt 2>&1
echo done > $R/done
