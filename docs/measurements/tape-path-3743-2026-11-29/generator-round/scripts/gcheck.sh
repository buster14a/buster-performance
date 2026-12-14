#!/bin/bash
# gcheck.sh: a generator change's gates: the corpus's objects the same as the first generator's (same.sh), test-tape
# built for CI's vector target and run, the static analyzer's command.
cd /home/user/work/gen2 && ./same.sh
B=/home/user/buster
VF="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni"
cd /home/user/work/int && clang -O1 -g $VF -I$B/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror tt_main.c $B/src/buster/compiler/c_tape.c -o tt 2>&1 | grep -E "error|warning" -A3 | head -12; ./tt | tail -1
cd $B && echo "analyzer: $(clang $VF -O3 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror --analyze -Xanalyzer -analyzer-output=text -Xclang -analyzer-werror -ferror-limit=0 -fno-color-diagnostics src/buster/compiler/c_tape.c -o /dev/null 2>&1 | grep -cE '(error|warning): ') findings"
