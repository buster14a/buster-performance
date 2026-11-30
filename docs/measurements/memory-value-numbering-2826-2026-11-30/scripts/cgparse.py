#!/usr/bin/env python3
# Parse a callgrind --dump-instr=yes output into per-address Ir counts (self cost only), then annotate an objdump
# disassembly of one function with them. Usage: cgparse.py OUT BINARY FUNCTION LOADBASE
import re
import subprocess
import sys


def parse(path):
    counts = {}
    last = 0
    in_calls = False
    with open(path) as f:
        for line in f:
            line = line.rstrip('\n')
            if not line or line[0] in 'cfjo' and '=' in line.split(' ')[0]:
                # fn=, fl=, cfn=, calls=, jump= ...
                if line.startswith('calls='):
                    in_calls = True
                continue
            if '=' in line.split(' ')[0]:
                if line.startswith('calls='):
                    in_calls = True
                continue
            m = re.match(r'^(0x[0-9a-fA-F]+|[+-]\d+|\*)\s+(.*)$', line)
            if not m:
                continue
            pos = m.group(1)
            if pos.startswith('0x'):
                addr = int(pos, 16)
            elif pos == '*':
                addr = last
            else:
                addr = last + int(pos)
            last = addr
            rest = m.group(2).split()
            if in_calls:
                # the line after calls= is the call cost (inclusive): skip
                in_calls = False
                continue
            if rest:
                counts[addr] = counts.get(addr, 0) + int(rest[1])
    return counts


def main():
    out, binary, function, base = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4], 16)
    counts = parse(out)
    dis = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '-M', 'intel', binary], capture_output=True, text=True).stdout
    inside = False
    total = 0
    for line in dis.splitlines():
        if line.endswith('<%s>:' % function):
            inside = True
            continue
        if inside and line.strip() == '':
            break
        if inside:
            m = re.match(r'^\s*([0-9a-f]+):\s*(.*)$', line)
            if m:
                a = int(m.group(1), 16)
                c = counts.get(a + base, 0)
                total += c
                print('%12d  %s' % (c, line))
    print('total', total, file=sys.stderr)


main()
