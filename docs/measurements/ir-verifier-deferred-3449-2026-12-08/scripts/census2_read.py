#!/usr/bin/env python3
# census2_read.py FILE...: the rows ir_check_lanes gave the exact check, by opcode, summed over the files.
import struct, sys
names = {}
total = [0] * 512
for path in sys.argv[1:]:
    data = open(path, 'rb').read()
    values = struct.unpack('<512Q', data[8 * 14:8 * 14 + 8 * 512])
    total = [a + b for a, b in zip(total, values)]
    for l in open(path + '.names'):
        n, name = l.split()
        names[int(n)] = name
rows = [(total[2 * op] + total[2 * op + 1], total[2 * op + 1], total[2 * op], names.get(op, str(op))) for op in range(256)]
rows = sorted([r for r in rows if r[0] != 0], reverse=True)
print('%-24s %10s %16s %16s' % ('opcode', 'rows', 'columns proved', 'columns refused'))
for r in rows:
    print('%-24s %10d %16d %16d' % (r[3], r[0], r[1], r[2]))
print('%-24s %10d %16d %16d' % ('sum', sum(r[0] for r in rows), sum(r[1] for r in rows), sum(r[2] for r in rows)))
