#!/bin/bash
# chain5.sh: head2 with the ordered ranking alone never inlined (noinline-ordered.patch); benchmark-import over main,
# the control, head2, head3 and it, the gate over main, head2, head3 and it, and the lazy reader's code in each.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh head4 head2.patch gate.patch noinline-ordered.patch
./bench.sh b4 7 main control head2 head3 head4
./gate.sh g5 7 main head2 head3 head4
for v in head2 head3 head4; do objdump -d --no-show-raw-insn --disassemble=import_archive_lazy compiler-$v > asm-lazy-$v.txt; nm -S compiler-$v | grep -i " import_archive" > nm-$v.txt; done
echo done > chain5.status
