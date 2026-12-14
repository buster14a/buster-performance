#!/bin/bash
# chain4.sh: the reshaped loop (order2.patch: the end in a register, the call outside the batches' loop, the first
# start and the last end read from the records), with the gate; then the gate over main and it, 7 rounds; and both
# checks' code.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh order2 order2.patch gate.patch
./gate.sh g4 7 main order2
for v in main order2; do objdump -d --no-show-raw-insn --disassemble=foreign_debug_check_vector compiler-$v > asm-$v.txt; done
echo done > chain4.status
