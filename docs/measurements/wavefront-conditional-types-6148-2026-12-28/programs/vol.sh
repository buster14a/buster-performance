#!/bin/bash
# vol.sh FILE DRIVER... : memory accesses of each function, the driver's against clang's
f=$1; shift; clang -w -O2 -c $f -o /tmp/vc.o; "$@" -c $f -o /tmp/vo.o || exit 1
for fn in $(nm /tmp/vc.o | awk '$2=="T"{print $3}'); do
  c() { objdump -d --no-show-raw-insn --disassemble=$2 $1 | grep -v 'rbp\|lea\|call\|nop' | grep -c '(%'; }
  a=$(c /tmp/vo.o $fn); b=$(c /tmp/vc.o $fn); [ $a -ge $b ] || echo -n "$fn $a/$b  "; done; echo done
