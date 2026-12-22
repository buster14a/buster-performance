#!/bin/bash
# run2.sh HOLD: one hold per input and mode, at most about a minute each.
D=$HOME/buster-fast-bench/5845-claude; cd $D || exit 2
export EXCLUSIVE_OWNER=claude-5845 EXCLUSIVE_TITLE="Linker: --merge-strings note (#5845)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5845
[ -x placed/head-5136 ] || { ~/buster-fast-bench/exclusive.sh timeout -k 5 100 scripts/place.sh > logs/place.log 2>&1; rc=$?; echo "place exit $rc"; [ $rc = 0 ] || exit 1; }
python3 scripts/lists2.py
for i in "hello_1t 1000" "pie_o_1t 450" "abs_o_1t 450" "pie_g_1t 300" "hello_mt 800" "pie_o_mt 450" "abs_o_mt 450" "pie_g_mt 300"; do set -- $i $1
    ~/buster-fast-bench/exclusive.sh timeout -k 5 118 scripts/hold.sh $1 $3 $2 1; echo "$1 h$3 exit $?"; done; echo finished
