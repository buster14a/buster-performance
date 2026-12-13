#!/bin/bash
# mem.sh NAME COMPILER INPUT [FLAG]: IBS op samples (perf mem) over 20 links, by symbol, data source and address.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=${4:-}
cat > prof/$name.mem.sh <<RUN
#!/bin/bash
for i in \$(seq 20); do taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) || exit 1; done
RUN
chmod +x prof/$name.mem.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf mem record -o prof/$name.mem.data ./prof/$name.mem.sh > prof/$name.mem.log 2>&1
perf mem report -i prof/$name.mem.data --comm compiler-$compiler --stdio --sort=symbol,mem 2>/dev/null | grep -v "^$" | head -60 > prof/$name.mem.txt
