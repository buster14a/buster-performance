#!/bin/bash
# chain2.sh: the second form (head2.patch: no masks of constants, the size pass's batch kept for a single one), its
# gate against main, and the 16-bit immediates left in the writer's functions.
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=unwind-writer EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
rm -f chain2.status
./mk.sh head2 head2.patch; [ "$(cat mk-head2.status)" = ok ] || { echo "failure head2" > chain2.status; exit 1; }
for v in main head2; do
    objdump -d --no-show-raw-insn compiler-$v | awk '/^[0-9a-f]+ <unwind_(batch|write|function_parts|tails_vector|function_vector|parts_bytes)[.a-z_]*>:/{on=1; name=$2} /^$/{on=0} on && /mov +\$0x[0-9a-f]+,%[a-z0-9]+w$/{print name, $0}' > imm16-$v.txt
done
$L ./gate.sh g2 5 main head2
echo done > chain2.status
