#!/bin/bash
# chain1.sh: main's tree and the change's (head.patch), each with the gate, then the gate, 7 rounds; and both readers'
# code.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh main gate.patch
./mk.sh head head.patch gate.patch
./gate.sh g1 7 main head
for v in main head; do objdump -d --no-show-raw-insn --disassemble=import_archive_index_parse compiler-$v > asm-parse-$v.txt; done
echo done > chain1.status
