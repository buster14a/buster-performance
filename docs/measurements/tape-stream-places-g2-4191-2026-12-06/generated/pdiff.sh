#!/bin/sh
# pdiff.sh FILE: diff of the tape's and the lowering's texts of fn
/home/user/buster/build/compiler test-tape-stream -w --print fn $1 > /tmp/claude-0/s/679382677435/scratchpad/gen/pd.txt 2>&1
awk '/^--- tape|\(tape\)/{w="t"} /^--- lowered|\(lowered\)/{w="l"} w=="t"{print > "/tmp/claude-0/s/679382677435/scratchpad/gen/pt.txt"} w=="l"{print > "/tmp/claude-0/s/679382677435/scratchpad/gen/pl.txt"}' /tmp/claude-0/s/679382677435/scratchpad/gen/pd.txt
diff /tmp/claude-0/s/679382677435/scratchpad/gen/pt.txt /tmp/claude-0/s/679382677435/scratchpad/gen/pl.txt
