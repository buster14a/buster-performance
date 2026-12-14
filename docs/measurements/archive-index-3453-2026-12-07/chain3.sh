#!/bin/bash
# chain3.sh: a control, main with code of no effect before the archive readers (control.patch) and the gate; then
# benchmark-import by main, the control and head2, 7 rounds, and the gate over the three.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh control control.patch gate.patch
./bench.sh b2 7 main control head2
./gate.sh g3 7 main control head2
for f in import_archive_vector import_archive; do objdump -d --no-show-raw-insn --disassemble=$f compiler-main > asm-$f-main.txt; objdump -d --no-show-raw-insn --disassemble=$f compiler-control > asm-$f-control.txt; objdump -d --no-show-raw-insn --disassemble=$f compiler-head2 > asm-$f-head2.txt; done
echo done > chain3.status
