#!/bin/bash
# chain6.sh: head2 with the special members' parse alone never inlined (noinline-specials.patch); benchmark-import over
# main, the control, head2, head3 and it, and the gate over main, head2, head3 and it.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh head5 head2.patch gate.patch noinline-specials.patch
./bench.sh b5 7 main control head2 head3 head5
./gate.sh g6 7 main head2 head3 head5
nm -S compiler-head5 | grep -i " import_archive" > nm-head5.txt
echo done > chain6.status
