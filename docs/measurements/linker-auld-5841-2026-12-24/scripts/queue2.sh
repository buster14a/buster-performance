#!/bin/bash
cd ~/buster-fast-bench/auld-claude
export EXCLUSIVE_OWNER=claude-auld EXCLUSIVE_TITLE="Linker: auld against buster-ld (#5841)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5841
g() { ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash ./group.sh "$@" 2>> group.err < /dev/null; echo "group $* exit $?"; }
[ -s res/check.auld_o.tsv ] || ~/buster-fast-bench/exclusive.sh timeout -k 5 60 ./hold.sh check auld_o 1 - > log.check.auld_o 2>&1 < /dev/null
for h in 1 2; do
    g warm $h 21 hello_pie hello_static sqlite_o sqlite_g auld_o synthcpp_o
    g warm $h 15 synth_o synth_g
    g warm $h 11 synthcpp_g
done
g fresh 1 11 hello_pie hello_static sqlite_o sqlite_g auld_o synthcpp_o
echo finished
