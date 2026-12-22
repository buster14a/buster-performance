#!/bin/bash
# count.sh: on one lane, user instructions, cycles and mispredicts of five links a binary, then the --time phases of 15 interleaved links.
cd ~/buster-fast-bench/5987-claude; mkdir -p results/count /dev/shm/5987-claude
for i in buster_self synth_o synthcpp_o hello_static; do while IFS= read -r l; do IFS=$'\t' read -r -a f <<< "$l"
 taskset -c 2 perf stat -x, -r 5 -e instructions:u,cycles:u,branch-misses:u -o results/count/$i.${f[0]}.stat "${f[@]:3}" > /dev/null 2>&1; done < lists/$i.1t.list; done
for r in $(seq 15); do while IFS= read -r l; do IFS=$'\t' read -r -a f <<< "$l"; taskset -c 2 "${f[@]:3}" --time >> results/count/buster_self.${f[0]}.time 2>&1; done < lists/buster_self.1t.list; done
rm -rf /dev/shm/5987-claude
