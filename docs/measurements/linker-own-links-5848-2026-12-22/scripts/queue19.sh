#!/bin/bash
cd ~/buster-fast-bench/5848-claude || exit 2
export EXCLUSIVE_OWNER=claude-5848 EXCLUSIVE_TITLE="Linker: #5906 final head at four placements, ten inputs" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5906
while pgrep -f scripts/queue18.sh > /dev/null; do sleep 5; done
x(){ ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash scripts/fs.sh "$@" >> fs/log 2>&1; }
x 1 1t 2 18 hello_pie hello_static sqlite_o sqlite_g raddbg; x 1 mt 2 98 synth_o; x 1 mt 2 98 synth_g; x 1 mt 2 18 hello_pie hello_static sqlite_o sqlite_g raddbg
x 1 1t 1 32 synth_o buster_self synthcpp_o; x 1 1t 1 48 synth_g synthcpp_g; x 1 mt 2 48 buster_self synthcpp_o; x 1 mt 2 98 synthcpp_g; x 2 mt 2 48 synth_o synth_g; x 2 mt 2 18 hello_pie hello_static sqlite_o sqlite_g raddbg
echo done > fs/done
