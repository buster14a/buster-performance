#!/usr/bin/env bash
# zt2 with debug information (zt2g): nm_macro.c's instructions and cycles by source line and by instruction
# (40 compiles, periods of 1,000,003 instructions and 100,003 cycles). After measure-zyd10.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd10.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../zt2g 962a5c53f >/dev/null 2>&1
git -C zt2g apply "$PWD"/zyd/zt2-src.patch && git -C zt2g diff --stat | tail -1
( cd zt2g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=1 ./build.sh --config Release > ../build-zt2g.log 2>&1; echo "build exit $?" )
mkdir -p zyd11
for ev in instructions:u:1000003 cycles:u:100003; do
    e=${ev%:*}; c=${ev##*:}; n=${e%%:*}
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -e $e -c $c -o /dev/shm/3743-zyd11.data -- bash -c 'for i in $(seq 1 40); do ./zt2g/build/compiler --tape -c zyd/nm_macro.c -o /dev/shm/3743-zyd11.o; done' 2> zyd11/record-$n.txt
    perf report -i /dev/shm/3743-zyd11.data --no-children --comm compiler --sort sym -q --stdio -n 2>/dev/null | head -20 > zyd11/symbols-$n.txt
    perf report -i /dev/shm/3743-zyd11.data --no-children --comm compiler --symbols tape_cc_refill --sort srcline -q --stdio -n 2>/dev/null | head -60 > zyd11/lines-$n.txt
    perf annotate -i /dev/shm/3743-zyd11.data --stdio -s tape_cc_refill --no-source 2>/dev/null > zyd11/annotate-$n.txt
done
rm -f /dev/shm/3743-zyd11.data /dev/shm/3743-zyd11.o
echo done
} > measure-zyd11.log 2>&1
