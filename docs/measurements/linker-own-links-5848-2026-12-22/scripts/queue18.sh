#!/bin/bash
cd ~/buster-fast-bench/5848-claude || exit 2
export EXCLUSIVE_OWNER=claude-5848 EXCLUSIVE_TITLE="Linker: #5906 final head against main, ten inputs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5906
x(){ ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash scripts/fg.sh "$@" >> fg/log 2>&1; }
~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash scripts/fgsame.sh hello_pie hello_static sqlite_o sqlite_g raddbg buster_self synth_o synth_g synthcpp_o synthcpp_g > fg/same.txt 2> fg/same.err
x 1 1t 8 18 hello_pie hello_static sqlite_o sqlite_g raddbg; x 1 mt 8 98 synth_o; x 1 mt 8 98 synth_g; x 1 mt 8 18 hello_pie hello_static sqlite_o sqlite_g raddbg
x 1 1t 4 32 synth_o buster_self synthcpp_o; x 1 1t 4 48 synth_g synthcpp_g; x 1 mt 8 48 buster_self synthcpp_g; x 1 mt 8 48 synthcpp_o sqlite_o; x 2 mt 8 32 synth_o synth_g buster_self; x 2 mt 8 18 hello_pie hello_static sqlite_o sqlite_g raddbg; x 2 mt 8 48 synthcpp_o synthcpp_g
echo done > fg/done
