#!/usr/bin/env bash
# The front's cycles by source line on raddbg_server_main.c and metagen_main.c: #3953's tree (main fd2663b8f with
# lcfinal.patch) built with debug information (lcg), 60 compiles in one recording at a period of 100,003 cycles.
# Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../lcg fd2663b8f >/dev/null 2>&1
git -C lcg apply "$PWD"/zyd/lcfinal.patch && git -C lcg diff --stat | tail -1
( cd lcg && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=1 ./build.sh --config Release > ../build-lcg.log 2>&1; echo "build exit $?" )
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
compiler=$PWD/lcg/build/compiler
for unit in raddbg_server/raddbg_server_main metagen/metagen_main; do
    name=$(basename $unit)
    mkdir -p srcline2/$name
    printf '%q ' "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-src.o > /dev/shm/3743-claude-rad-src.cmd
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-claude-rad-src.data -- bash -c 'for i in $(seq 1 60); do eval "$(cat /dev/shm/3743-claude-rad-src.cmd)"; done' )
    perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -50 > srcline2/$name/symbols.txt
    for sym in front_segment front_engine front_substitute tape_cc_refill front_skip front_define_from front_line_tokens_into front_ident_slow front_raw_token front_lex_line; do
        perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --symbols "$sym" --sort srcline -q --stdio 2>/dev/null | head -80 > "srcline2/$name/$sym.txt"
    done
    rm -f /dev/shm/3743-claude-rad-src.data /dev/shm/3743-claude-rad-src.o /dev/shm/3743-claude-rad-src.cmd
done
echo done
} > measure-srcline2.log 2>&1
