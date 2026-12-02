#!/usr/bin/env bash
# 100,000 uses of NM(x) (`, x`, Zydis's ZYDIS_NOTMIN) in a table against the same table written out: what a plain
# plan's use costs, by grow4 (main+#3951) and zt1. After measure-zyd5.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd5.log 2>/dev/null; do sleep 20; done
mkdir -p zyd6
for c in grow4 zt1; do
    for u in nm_macro nm_plain; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 20 -e cycles:u,instructions:u,branch-misses:u -o zyd6/$c-$u.txt ./$c/build/compiler --tape -c zyd/$u.c -o /dev/shm/3743-zyd6-$c-$u.o
        echo "$c $u $(grep -v '^#' zyd6/$c-$u.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
    done
done
cmp /dev/shm/3743-zyd6-grow4-nm_macro.o /dev/shm/3743-zyd6-zt1-nm_macro.o && echo "macro objects SAME"
cmp /dev/shm/3743-zyd6-grow4-nm_macro.o /dev/shm/3743-zyd6-grow4-nm_plain.o && echo "macro and plain objects SAME"
rm -f /dev/shm/3743-zyd6-*.o
echo done
} > measure-zyd6.log 2>&1
