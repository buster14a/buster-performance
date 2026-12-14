#!/bin/bash
# fills.sh NAME COMPILER INPUT [FLAG]: demand fills from L3 (local_ccx) and DRAM over 20 links, by symbol.
cd ~/buster-fast-bench/4359-claude || exit 1
export EXCLUSIVE_OWNER=claude-4359 EXCLUSIVE_TITLE='GitHub issue #4359' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4359
name=$1; compiler=$2; input=$3; flag=${4:-}
cat > prof/$name.fills.sh <<RUN
#!/bin/bash
for i in \$(seq 20); do taskset -c 2 ./compiler-$compiler link-foreign $flag --lanes 1 \$(cat inputs/$input.args) || exit 1; done
RUN
chmod +x prof/$name.fills.sh
~/buster-fast-bench/exclusive.sh timeout -k 5 300 perf record -q -e ls_dmnd_fills_from_sys.local_ccx:u -c 50 -e ls_dmnd_fills_from_sys.dram_io_all:u -c 50 -e ls_dmnd_fills_from_sys.local_l2:u -c 50 -o prof/$name.fills.data ./prof/$name.fills.sh > /dev/null 2>&1
perf report -i prof/$name.fills.data --comm compiler-$compiler --no-children --sort symbol -n --stdio 2>/dev/null | grep -v "^$" | grep -E "^# Samples|^# Event|^ " | head -60 > prof/$name.fills.txt
