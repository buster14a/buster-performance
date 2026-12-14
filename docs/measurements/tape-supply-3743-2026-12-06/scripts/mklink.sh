#!/bin/bash
# mklink.sh NAME OBJECT [ORDER]: the znver5 Release link with the tape unit's object replaced by OBJECT, kept as
# links/NAME.link. The command is ninja's own for Release/compiler.link. With ORDER (a list of functions), the
# linker script gets one more output section in front of .text that takes those functions' .text.hot sections from
# the tape unit's object in that order (clang's -fbasic-block-sections=list= names a listed function's cluster so).
set -euo pipefail
name=$1; object=$2; order=${3:-}
N=/tmp/claude-0/s/028635369312/scratchpad/next
B=/home/user/buster/build/cmake/znver5-g0
mkdir -p $N/layout/$name
cp "$object" $N/layout/$name/c_tape.c.o
script=$B/start-order.ld
if [ -n "$order" ]; then
    script=$N/layout/$name/start-order.ld
    python3 - "$B/start-order.ld" "$order" "$script" <<'PY'
import sys
src, order, out = sys.argv[1:4]
text = open(src).read()
names = [l.strip() for l in open(order) if l.strip()]
block = '    .text.buster_tape : ALIGN(64)\n    {\n' + ''.join('        */c_tape.c.o(.text.hot.%s)\n' % n for n in names) + '    }\n'
mark = '    .text.buster_checker :\n'
assert text.count(mark) == 1
open(out, 'w').write(text.replace(mark, block + mark))
PY
fi
cd $B
line=$(ninja -f build-Release.ninja -t commands Release/compiler.link | tail -1)
line=${line//CMakeFiles\/buster_c_tape.dir\/Release\/src\/buster\/compiler\/c_tape.c.o/$N/layout/$name/c_tape.c.o}
line=${line//-Wl,-T,$B\/start-order.ld/-Wl,-T,$script}
line=${line//-o Release\/compiler.link/-o $N/links/$name.link}
case "$line" in *"$N/layout/$name/c_tape.c.o"*"$N/links/$name.link"*) ;; *) echo "the link line was not rewritten" >&2; exit 1;; esac
bash -c "$line"
echo "$name $(sha256sum $N/links/$name.link | cut -c1-16) $(stat -c %s $N/links/$name.link) bytes"
