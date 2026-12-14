#!/usr/bin/env bash
# The directives' cycles by source line on metagen_main.c and radbin_main.c: #3950's tree (eng8) built with debug
# information (eng8g), 60 compiles a unit in one recording at a period of 100,003 cycles. Each step locks alone.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng8g 962a5c53f >/dev/null 2>&1
git -C eng8g apply "$PWD"/eng8-src.patch && git -C eng8g diff --stat | tail -1
( cd eng8g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=1 ./build.sh --config Release > ../build-eng8g.log 2>&1; echo "build exit $?" )
kit=~/buster-fast-bench/3743-claude-rad/raddebugger-tape-5b0d5f6
source "$kit/options.sh"
compiler=$PWD/eng8g/build/compiler
mkdir -p srcline2
for unit in metagen/metagen_main radbin/radbin_main; do
    name=$(basename $unit)
    printf '%q ' "$compiler" "${rad_flags[@]}" "../src/$unit.c" -o /dev/shm/3743-claude-rad-src.o > /dev/shm/3743-claude-rad-src.cmd
    ( cd "$kit/raddebugger/build" && ~/buster-fast-bench/exclusive.sh taskset -c 2 perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-claude-rad-src.data -- bash -c 'for i in $(seq 1 60); do eval "$(cat /dev/shm/3743-claude-rad-src.cmd)"; done' )
    perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --sort sym -q --stdio 2>/dev/null | head -40 > srcline2/$name-symbols.txt
    for sym in front_segment front_lex_line front_skip front_define_from front_line_tokens_into front_line_name front_condition front_line_word front_engine front_substitute; do
        perf report -i /dev/shm/3743-claude-rad-src.data --no-children --comm compiler --symbols "$sym" --sort srcline -q --stdio 2>/dev/null | head -50 > "srcline2/$name-$sym.txt"
    done
    rm -f /dev/shm/3743-claude-rad-src.data /dev/shm/3743-claude-rad-src.o /dev/shm/3743-claude-rad-src.cmd
    echo "$name done"
done
echo done
} > measure-srcline2.log 2>&1
