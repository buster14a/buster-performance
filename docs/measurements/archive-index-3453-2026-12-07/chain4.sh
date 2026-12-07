#!/bin/bash
# chain4.sh: head2 with the special members' parse and the ordered ranking never inlined (noinline.patch), so that
# every unit's whole-archive reader calls the code the gate measures; benchmark-import over main, the control, head2 and
# it, the gate over main, head2 and it, and one read's instructions by function.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
./mk.sh head3 head2.patch gate.patch noinline.patch
./bench.sh b3 7 main control head2 head3
./gate.sh g4 7 main head2 head3
nm -S compiler-head3 | grep -i " import_archive" > nm-head3.txt
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='lazy archive index' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
a=$(nm -S compiler-head3 | awk '$4 == "import_archive_vector" { print $1, $2 }' | sort -k2 | tail -1 | cut -d' ' -f1)
sed "s/break \*import_archive_vector if/break *0x$a if/" count.py > c1/count-head3.py
COUNT_LENGTH=155192 COUNT_OUT=c1/atomic-head3.txt ~/buster-fast-bench/exclusive.sh timeout 400 gdb -q -batch -x c1/count-head3.py ./compiler-head3 > c1/atomic-head3.log 2>&1
echo done > chain4.status
