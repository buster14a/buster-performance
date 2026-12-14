#!/usr/bin/env bash
# zt2 (zt1 with front_resolve's cursor, next hit and tape count in registers, written through to F, and the epoch
# tests forced inline): built, then nm_macro.c, nm_plain.c and Zydis alone by grow4, zt1 and zt2 (perf stat, 10 runs).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd9.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../zt2 962a5c53f >/dev/null 2>&1
git -C zt2 apply "$PWD"/zyd/zt2-src.patch && git -C zt2 diff --stat | tail -1
./bp-build.sh zt2; tail -1 build-zt2.log
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p zyd10
for c in grow4 zt1 zt2; do
    for u in nm_macro nm_plain; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 10 -e cycles:u,instructions:u,branch-misses:u -o zyd10/$c-$u.txt ./$c/build/compiler --tape -c zyd/$u.c -o /dev/shm/3743-zyd10-$c-$u.o
        echo "$c $u $(grep -v '^#' zyd10/$c-$u.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
    done
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 10 -e cycles:u,instructions:u,branch-misses:u -o ~/buster-fast-bench/3743-claude-rad/zyd10/$c-zydis.txt ~/buster-fast-bench/3743-claude-rad/$c/build/compiler "${rad_flags[@]}" ../src/zydis_only.c -o /dev/shm/3743-zyd10-$c-zydis.o )
    echo "$c zydis $(grep -v '^#' zyd10/$c-zydis.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
done
cmp /dev/shm/3743-zyd10-grow4-nm_macro.o /dev/shm/3743-zyd10-zt2-nm_macro.o && cmp /dev/shm/3743-zyd10-grow4-zydis.o /dev/shm/3743-zyd10-zt2-zydis.o && echo "objects SAME"
rm -f /dev/shm/3743-zyd10-*.o
echo done
} > measure-zyd10.log 2>&1
