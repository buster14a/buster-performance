#!/bin/bash
D=~/buster-fast-bench/4371-claude
export EXCLUSIVE_OWNER=claude-4371 EXCLUSIVE_TITLE="#4371 growth follow-up: 9700X before/fix/pair" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4371
X=~/buster-fast-bench/exclusive.sh
cd $D
[ -d pair ] || git clone -q fix pair
cd pair && git checkout -q -f 8ab45a484df83a081a924cf57933e6f32e2d9113 && git fetch -q https://github.com/buster14a/buster claude/ident-grow-pair-4371 && git -c user.name=bench -c user.email=bench@localhost cherry-pick cd852ee399fd7cfadd59c2ed4ea16a8c70e79430 > /dev/null && git log --oneline -1 || { echo pick-failed; exit 1; }
$X timeout -k 10 1800 ./build.sh --config Release > $D/build-pair.log 2>&1 || { echo build-failed; exit 1; }
cp build/compiler $D/compiler-pair
cd $D && mkdir -p run3 && cd run3
export COMPILERS="before fix pair"
sed -e 's|\$D/results.tsv|$D/run3/results.tsv|g; s|\$D/objects.log|$D/run3/objects.log|g; s|\$D/system.log|$D/run3/system.log|g; s|cmp -s $D/obj-before.o $D/obj-after.o \&\& cmp -s $D/obj-before.o $D/obj-fix.o|cmp -s $D/obj-before.o $D/obj-fix.o \&\& cmp -s $D/obj-before.o $D/obj-pair.o|' $D/inner.sh > $D/inner3.sh
for f in enum20000 enum80000 enum160000 enum320000 enum640000 int80000 int320000 static80000 long200000; do
  $X timeout -k 5 300 bash $D/inner3.sh 11 $f $D/inputs -c -w $f.c 2>> $D/run3/busy.log
done
$X timeout -k 5 300 bash $D/inner3.sh 11 sqlite3 ~/buster-fast-bench/4400-opencode/inputs -c -w sqlite3.c 2>> $D/run3/busy.log
RAD=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source $RAD/options.sh
for u in "${rad_units[@]}"; do
  $X timeout -k 5 300 bash $D/inner3.sh 11 $(basename $u) $RAD/raddebugger/build "${rad_flags[@]}" ../src/$u.c 2>> $D/run3/busy.log
done
cat > $D/prof4.sh <<'P'
#!/bin/bash
D=~/buster-fast-bench/4371-claude; cd $D/inputs
for f in enum80000 enum160000; do for c in before fix pair; do for e in cycles:u branch-misses:u instructions:u; do
  perf record -q -e $e -c 20000 -o $D/r.data -- taskset -c 2 bash -c "for i in \$(seq 20); do $D/compiler-$c -c -w $f.c -o $D/p.o; done" >/dev/null 2>&1
  echo "== $f $c $e"
  perf report -i $D/r.data --stdio --no-children --comm compiler-$c --sort sym -F sample,sym 2>/dev/null | grep -v '^#' | grep -v '^$' | sort -n -r | head -9
done; done; done
P
chmod +x $D/prof4.sh
$X timeout -k 5 600 $D/prof4.sh > $D/run3/prof4.txt 2>> $D/run3/busy.log
echo done > $D/run3/status
