#!/usr/bin/env python3
# ann.py EXE HIST SYMBOL: the disassembly of SYMBOL with stephist's count before each instruction and its source line.
import subprocess, sys, re
exe, hist, sym = sys.argv[1:4]
counts = {}
for l in open(hist):
    if l.startswith('#'): continue
    o, c = l.split(); counts[int(o, 16) + 0x400000] = int(c)
dis = subprocess.run(['/usr/local/bin/llvm-objdump', '-d', '--no-show-raw-insn', '-l', '--disassemble-symbols=' + sym, exe], capture_output=True, text=True).stdout
line = ''
for l in dis.split('\n'):
    m = re.match(r'\s*([0-9a-f]+):\s+(.*)$', l)
    if m:
        a = int(m.group(1), 16)
        print('%8d %x %-70s %s' % (counts.get(a, 0), a, m.group(2).replace('\t', ' '), line))
    elif l.startswith('; ') and ':' in l:
        line = l[2:].split('/')[-1]
