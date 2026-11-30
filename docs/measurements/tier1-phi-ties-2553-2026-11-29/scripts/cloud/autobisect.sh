#!/usr/bin/env bash
# autobisect.sh: binary search over main's first-parent merges in (8e4d3287, 2b477f6c9] for the first whose lvm.c has
# more than 20 swaps through r11 in luaV_execute (main's 44, 8e4d3287's 7). Incremental builds in the bis worktree.
S=/tmp/claude-0/-home-user/df9fcf9e-b1ce-56aa-9817-5ce73d395774/scratchpad
I=$S/inputs
cd /home/user/buster
mapfile -t list < <(git log --format=%h --first-parent --reverse 8e4d3287..2b477f6c9)
lo=-1; hi=$((${#list[@]} - 1))   # list[hi] is bad; lo is good (-1 = 8e4d3287)
probe()
{
    local c=$1
    (cd $S/bis && git checkout -q --detach $c && BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $S/bis-build-$c.log 2>&1) || { echo "$c build-failed"; return 2; }
    mkdir -p $S/probe-$c && cd $S/probe-$c
    $S/bis/build/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' $I/lua-5.4.8/src/lvm.c -o lvm.o
    objdump -d --no-show-raw-insn lvm.o | awk '/<luaV_execute>:/{f=1} f && /^$/{f=0} f' > lvm.dis
    local swaps=$(grep -c 'mov    %r11,' lvm.dis) leas=$(grep -c 'disptab\|rip' lvm.dis)
    echo "$c swaps=$swaps rip-leas=$leas $(cd /home/user/buster && git log -1 --format=%s $c | cut -c1-70)"
    [ $swaps -gt 20 ]
}
while [ $((hi - lo)) -gt 1 ]; do
    mid=$(((lo + hi) / 2))
    if probe ${list[$mid]}; then hi=$mid; else lo=$mid; fi
done
echo "FIRST BAD: ${list[$hi]} $(git log -1 --format=%s ${list[$hi]})"
