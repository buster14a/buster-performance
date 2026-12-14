#!/bin/bash
# chain6.sh: as order3, but each batch also writes the end to `checked`, so that the one-at-a-time route needs no
# store before it (order4.patch), with the gate; then the gate over main, order3 and it, 7 rounds; and its check's code.
cd ~/buster-fast-bench/3453-debug-claude-fable || exit 1
./mk.sh order4 order4.patch gate.patch
./gate.sh g6 7 main order3 order4
objdump -d --no-show-raw-insn --disassemble=foreign_debug_check_vector compiler-order4 > asm-order4.txt
echo done > chain6.status
