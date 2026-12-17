#!/usr/bin/env bash
# Rerun after the rebase: gates (head and base), object comparison, then the paired timing, perf-stages and musl counters.
set -u
D=$HOME/buster-fast-bench/5327-claude
cd $D
git -C buster fetch -q origin claude/wf-splice-skip-5327 main
git -C buster checkout -q 130c267f4; git -C base checkout -q --detach a006e5cd4
git -C buster log -1 --oneline; git -C base log -1 --oneline
sed -i "s/for v in new; do/for v in new base; do/" gates.sh
rm -f gates-*.log gates-summary.txt
./gates.sh a006e5cd4
n=0; d=0; : > objects2.txt
while read f; do n=$((n+1)); if cmp -s "tmp-new/$f" "tmp-base/$f"; then echo "same $f" >> objects2.txt; else d=$((d+1)); echo "differs $f" >> objects2.txt; fi; done < <(cd tmp-new && find . -name "*.o" | sort)
echo "objects: $n compared, $d differ" >> gates-summary.txt
cd perf && rm -rf base head logs commits.txt sha256.txt bench.log
EXCLUSIVE_OWNER=claude-5327 EXCLUSIVE_TITLE="Wavefront #5293: build bench arms" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5346 ~/buster-fast-bench/exclusive.sh ./build.sh > build.log 2>&1
./bench.sh > bench.log 2>&1
EXCLUSIVE_OWNER=claude-5327 EXCLUSIVE_TITLE="Wavefront #5293: perf-stages by stage" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5346 ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./stages-all.sh > logs/perf-stages-all.txt 2>&1
EXCLUSIVE_OWNER=claude-5327 EXCLUSIVE_TITLE="Wavefront #5293: musl counters" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5346 ~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./muslstat.sh > logs/musl-stat.txt 2>&1
echo ALL3-DONE >> $D/gates-summary.txt
