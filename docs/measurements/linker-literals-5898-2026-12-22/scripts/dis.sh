#!/bin/bash
# dis.sh FUNCTION A B: how many lines of the two builds' machine code of a function differ, addresses masked
S=/tmp/claude-0/s/830749957746/scratchpad; n=0
for b in "$2" "$3"; do n=$((n+1)); objdump -d --no-show-raw-insn --disassemble=$1 $b | grep -E "^\s+[0-9a-f]+:" | sed -E 's/^\s+[0-9a-f]+:\s+//; s/#.*//; s/-?0x[0-9a-f]+\(%rip\)/RIP/g; s/^(j[a-z]+|call)\s+.*/\1/; s/\s+/ /g' | grep -vE "^(nop|data16|xchg %ax,%ax|cs nop)" > $S/d$n; done
echo "$1: $(wc -l < $S/d1) against $(wc -l < $S/d2) instructions, $(diff $S/d1 $S/d2 | grep -c '^[<>]') lines differ"
