#!/bin/bash
# faults.sh NAME COMPILER INPUT [FLAG]: every page fault of 10 links of inputs/INPUT.args, by the function that took it.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=${4:-}
cat > prof/$name.faults.sh <<RUN
#!/bin/bash
for i in \$(seq 10); do taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) || exit 1; done
RUN
chmod +x prof/$name.faults.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf record -q -e page-faults -c 1 -o prof/$name.faults.data ./prof/$name.faults.sh > /dev/null 2>&1
perf report -i prof/$name.faults.data --comm compiler-$compiler --no-children --sort symbol -n --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -25 > prof/$name.faults.txt
