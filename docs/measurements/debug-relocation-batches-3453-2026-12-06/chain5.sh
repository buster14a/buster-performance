#!/bin/bash
# chain5.sh: one loop, the end in a register, the first start and the last end read from the records (order3.patch),
# with the gate; then the gate over main and it, 7 rounds; and its check's code.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh order3 order3.patch gate.patch
./gate.sh g5 7 main order3
objdump -d --no-show-raw-insn --disassemble=foreign_debug_check_vector compiler-order3 > asm-order3.txt
echo done > chain5.status
