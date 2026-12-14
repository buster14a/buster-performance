#!/bin/bash
# chain23.sh: the fence rows, which the change leaves on the exact check, 15 rounds (w14); then the record's files.
cd ~/buster-fast-bench/3449-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3449 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4317
L=~/buster-fast-bench/exclusive.sh
$L env KINDS=fence timeout -k 5 420 ./rows.sh w14 15 b1 f1
python3 rows_table.py w14/rows.txt b1 f1 > w14.md 2> w14.err
for v in b1 f1; do nm -S compiler-$v | grep " ir_check_instruction\| ir_check_lanes\| ir_check_rows\| ir_call_records_proved\| ir_check_deferred" > symbols-$v.txt; done
./pack2.sh > pack2.log 2>&1
echo done > chain23.status
