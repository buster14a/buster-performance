#!/usr/bin/env python3
# The counting unit of count_lazy.py: a system header of 4,000 constants, 60% of them with a block comment after the
# value (glibc's elf.h's form), and a unit that includes it. Run in an empty directory; then
# gdb -batch -x count_lazy.py --args COMPILER --tape -c -isystem sys -o unit.o unit.c
import os, random
r = random.Random(7)
lines = ['#ifndef CONSTS_H', '#define CONSTS_H']
for i in range(4000):
    name = 'ELF_CONST_%s_%d' % (r.choice(['MAG', 'CLASS', 'DATA', 'OSABI', 'TYPE', 'MACHINE', 'FLAG']), i)
    value = r.choice(['0x%x' % r.randrange(1 << 20), '%d' % r.randrange(1000), '(1 << %d)' % r.randrange(31)])
    if r.random() < 0.6:
        lines.append('#define %s\t%s\t/* %s */' % (name, value, r.choice(['File identification byte index', 'Magic number byte', 'Back space, back char', 'Invalid class'])))
    else:
        lines.append('#define %s\t%s' % (name, value))
lines.append('#endif')
os.makedirs('sys', exist_ok=True)
open('sys/consts.h', 'w').write('\n'.join(lines) + '\n')
open('unit.c', 'w').write('#include <consts.h>\nint main(void)\n{\n    return ELF_CONST_DATA_0 > 0;\n}\n')
