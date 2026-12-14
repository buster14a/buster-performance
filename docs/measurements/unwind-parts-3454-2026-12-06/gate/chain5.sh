#!/bin/bash
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=unwind-writer EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
rm -f chain5.status
until [ -f chain4.status ]; do sleep 10; done
objdump -d --no-show-raw-insn compiler-final | awk '/^[0-9a-f]+ <unwind_(batch|write|function_parts|tails_vector|function_vector|parts_bytes)[.a-z_]*>:/{on=1; name=$2} /^$/{on=0} on && /mov +\$0x[0-9a-f]+,%[a-z0-9]+w$/{print name, $0}' > imm16-final.txt
$HOME/buster-fast-bench/exclusive.sh ./stat.sh s1 main head final
echo done > chain5.status
