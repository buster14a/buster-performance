#!/bin/sh
cd ~/buster-fast-bench/claude-pause
I=$HOME/buster-fast-bench/linker-inputs/f5cf1c344517031c
export EXCLUSIVE_OWNER=claude-pause EXCLUSIVE_TITLE="Linker comparison: scatter by pause" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnsEqEQ4DMaX8jePq8E
../exclusive.sh timeout -k 5 110 ./pause b $I 46 synth_o-default synthcpp_o-default > big.txt 2>big.err
../exclusive.sh timeout -k 5 110 ./pause b $I 46 hello_pie-default hello_pie-one > small.txt 2>small.err
echo done > finished
