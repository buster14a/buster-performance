#!/bin/bash
# prof.sh NAME COMPILER INPUT [FLAG]: perf record of cycles:u over 100 links of inputs/INPUT.args by compiler-COMPILER
# (with FLAG, e.g. --scalar), under the lock; reports by symbol into prof/NAME.txt.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=${4:-}
mkdir -p prof
cat > prof/$name.run.sh <<RUN
#!/bin/bash
for i in \$(seq 100); do taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) || exit 1; done
RUN
chmod +x prof/$name.run.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf record -q -e instructions:u -c 20000 -o prof/$name.data ./prof/$name.run.sh > prof/$name.log 2>&1
perf report -i prof/$name.data --no-children --sort symbol --percent-limit 0.3 --stdio > prof/$name.txt 2>/dev/null
