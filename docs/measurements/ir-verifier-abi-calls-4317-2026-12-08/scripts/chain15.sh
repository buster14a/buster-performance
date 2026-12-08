#!/bin/bash
cd ~/buster-fast-bench/3449-claude-epic || exit 1
L="env EXCLUSIVE_OWNER=claude-epic-4317 EXCLUSIVE_TITLE=Phase-C/D-scalar-route-work-#2924 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317 $HOME/buster-fast-bench/exclusive.sh"
rm -f chain15.status
$L env KINDS="hint fence" timeout -k 5 500 ./rows.sh w4 15 b0 r2
python3 rows_table.py w4/rows.txt b0 r2 > w4.md 2> w4.err
echo done > chain15.status
