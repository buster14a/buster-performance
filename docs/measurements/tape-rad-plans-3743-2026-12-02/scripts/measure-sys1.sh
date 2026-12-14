#!/usr/bin/env bash
# The syscalls of RAD's units by zt4 (strace -c, and the opens with their results). After measure-zyd13.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd13.log 2>/dev/null; do sleep 20; done
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
mkdir -p sys1
for unit in raddbg/raddbg_main metagen/metagen_main; do
    name=$(basename $unit)
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 strace -f -c -o ~/buster-fast-bench/3743-claude-rad/sys1/$name-summary.txt ~/buster-fast-bench/3743-claude-rad/zt4/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-sys1.o )
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 strace -f -e trace=openat,open,stat,newfstatat,statx,getdents64,readlink,access -o ~/buster-fast-bench/3743-claude-rad/sys1/$name-opens.txt ~/buster-fast-bench/3743-claude-rad/zt4/build/compiler "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-sys1.o )
    echo "$name: $(grep -c ENOENT sys1/$name-opens.txt) ENOENT, $(grep -c 'openat' sys1/$name-opens.txt) openat, $(wc -l < sys1/$name-opens.txt) lines"
done
rm -f /dev/shm/3743-sys1.o
echo done
} > measure-sys1.log 2>&1
