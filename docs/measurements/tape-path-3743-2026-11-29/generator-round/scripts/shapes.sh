#!/bin/bash
# shapes.sh [TAG]: the generator's instructions for one statement of each shape in shapes/*.i (2,000 copies in a
# function, less the empty function's), under callgrind with the haswell build ginstr.sh made.
cd /home/user/work/gen2/shapes
count() { valgrind --tool=callgrind --callgrind-out-file=/tmp/claude-0/sh.out /home/user/work/gen/gen-cg $1 -o /dev/null > /dev/null 2>&1; callgrind_annotate /tmp/claude-0/sh.out 2>/dev/null | grep -E "^ *[0-9,]+ \(" | grep -v "=>" | grep -E "c_tape_(cc|expr|values|types|x86|elf|shapes)\.c:" | awk '{ n = $1; gsub(",", "", n); s += n } END { print s }'; }
base=$(count empty.i)
out="${1:-now}:"
for f in *.i; do n=$(basename $f .i); [ $n = empty ] && continue; c=$(count $f); out="$out $n $(( (c - base) / 2000 ))"; done
echo "$out"
