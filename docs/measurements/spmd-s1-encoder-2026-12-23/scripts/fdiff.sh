#!/bin/bash
# fdiff A B FUNC...: the functions' machine code, addresses and rip offsets masked; prints the number of differing lines
a=$1; b=$2; shift 2
for f in "$@"; do
  for x in "$a" "$b"; do
    llvm-objdump -d --no-show-raw-insn --no-leading-addr --disassemble-symbols="$f" "$x" | tail -n +7 | sed -E 's/#.*$//; s/0x[0-9a-f]+(\(%rip\))/X\1/g; s/(j[a-z]+|call[a-z]*)[[:space:]]+0x[0-9a-f]+ <([^+>]*)(\+0x[0-9a-f]+)?>/\1 \2\3/; s/[[:space:]]+$//' > /tmp/fd.$$.$(basename "$x").txt
  done
  n=$(diff /tmp/fd.$$.$(basename "$a").txt /tmp/fd.$$.$(basename "$b").txt | grep -c '^[<>]')
  echo "$f: $(wc -l < /tmp/fd.$$.$(basename "$a").txt) lines, $n differ"
  rm -f /tmp/fd.$$.*
done
