#!/bin/bash
# stat.sh NAME COMPILER INPUT [FLAG]: perf stat over 50 links of inputs/INPUT.args, under the lock, into prof/NAME.stat.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=${4:-}
mkdir -p prof
cat > prof/$name.stat.sh <<RUN
#!/bin/bash
for i in \$(seq 50); do taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) || exit 1; done
RUN
chmod +x prof/$name.stat.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults,dTLB-load-misses,L1-dcache-load-misses -o prof/$name.stat ./prof/$name.stat.sh > /dev/null 2>&1
