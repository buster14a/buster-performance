#!/bin/bash
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 identifier table growth in place: 9700X before/after" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
X=~/buster-fast-bench/exclusive.sh
mkdir -p $D/inputs; cd $D/inputs
python3 - <<'PY'
for n in (20000, 80000, 160000, 320000, 640000):
    open(f"enum{n}.c","w").write("enum E {" + ",".join(f"E{i}" for i in range(n)) + "};\n")
for n in (80000, 320000):
    open(f"int{n}.c","w").write("".join(f"int g{i};\n" for i in range(n)))
open("static80000.c","w").write("".join(f"static int g{i} = {i};\n" for i in range(80000)))
open("long200000.c","w").write("".join(f"int a_rather_long_identifier_name_as_generated_code_has_them_{i:06d};\n" for i in range(200000)))
PY
: > $D/results.tsv; : > $D/objects.log; : > $D/system.log
for f in enum20000 enum80000 enum160000 enum320000 enum640000 int80000 int320000 static80000 long200000; do
  $X timeout -k 5 300 bash $D/inner.sh 11 $f $D/inputs -c -w $f.c 2>> $D/busy.log
done
SQ=~/buster-fast-bench/4400-opencode/inputs
$X timeout -k 5 300 bash $D/inner.sh 11 sqlite3 $SQ -c -w sqlite3.c 2>> $D/busy.log
RAD=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source $RAD/options.sh
for u in "${rad_units[@]}"; do
  $X timeout -k 5 300 bash $D/inner.sh 11 $(basename $u) $RAD/raddebugger/build "${rad_flags[@]}" ../src/$u.c 2>> $D/busy.log
done
# Where the cycles go at 320,000 names, both trees.
for c in before after; do
  $X timeout -k 5 120 bash -c "cd $D/inputs && perf record -q -e cycles:u -o $D/perf-$c.data taskset -c 2 $D/compiler-$c -c -w enum320000.c -o $D/p.o && perf report -i $D/perf-$c.data --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -12 > $D/perf-$c.txt" 2>> $D/busy.log
done
echo done > $D/measure.status
