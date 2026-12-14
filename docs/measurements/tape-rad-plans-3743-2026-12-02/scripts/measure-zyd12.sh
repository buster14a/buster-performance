#!/usr/bin/env bash
# zt4 (zt2 with simple invocations' arguments read from masks, copies of 16 tokens or fewer as one store, and plain
# plans copied in one pass under a bound): built, then nm_macro.c, nm_plain.c and Zydis alone by grow4, zt1 and zt4
# (perf stat, 10 runs).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd11.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../zt4 962a5c53f >/dev/null 2>&1
git -C zt4 apply "$PWD"/zyd/zt4-src.patch && git -C zt4 diff --stat | tail -1
./bp-build.sh zt4; tail -1 build-zt4.log
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p zyd12
for c in grow4 zt1 zt4; do
    for u in nm_macro nm_plain; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 10 -e cycles:u,instructions:u,branch-misses:u -o zyd12/$c-$u.txt ./$c/build/compiler --tape -c zyd/$u.c -o /dev/shm/3743-zyd12-$c-$u.o
        echo "$c $u $(grep -v '^#' zyd12/$c-$u.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
    done
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 10 -e cycles:u,instructions:u,branch-misses:u -o ~/buster-fast-bench/3743-claude-rad/zyd12/$c-zydis.txt ~/buster-fast-bench/3743-claude-rad/$c/build/compiler "${rad_flags[@]}" ../src/zydis_only.c -o /dev/shm/3743-zyd12-$c-zydis.o )
    echo "$c zydis $(grep -v '^#' zyd12/$c-zydis.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
done
cmp /dev/shm/3743-zyd12-grow4-nm_macro.o /dev/shm/3743-zyd12-zt4-nm_macro.o && cmp /dev/shm/3743-zyd12-grow4-zydis.o /dev/shm/3743-zyd12-zt4-zydis.o && echo "objects SAME"
rm -f /dev/shm/3743-zyd12-*.o
echo done
} > measure-zyd12.log 2>&1
