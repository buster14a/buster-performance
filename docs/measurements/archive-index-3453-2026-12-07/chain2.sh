#!/bin/bash
# chain2.sh: the special members parsed once for both readers, the network's keys by minimum and maximum, one scratch
# allocation, ranks by a prefix count (head2.patch), with the gate; then the gate over main, the first variant and it,
# 7 rounds; and its readers' code.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh head2 head2.patch gate.patch
./gate.sh g2 7 main head head2
objdump -d --no-show-raw-insn --disassemble=import_archive_lazy compiler-head2 > asm-lazy-head2.txt
objdump -d --no-show-raw-insn --disassemble=import_archive_lazy compiler-main > asm-lazy-main.txt
echo done > chain2.status
