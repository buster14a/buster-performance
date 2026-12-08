#!/usr/bin/env python3
# census_read.py FILE...: each census file's counters, and their sum.
import struct, sys
names = ['functions', 'rows', 'rows left by a batch', 'decided by a vector form (lifetime, parameter, casts)', 'calls', 'calls given the exact check', 'other rows given the exact check', 'of those, rows whose columns the batch refused', 'chunks given the exact sweep', 'rows of those chunks', 'chunks', 'chunks with rows left', 'batches', 'batches with rows left']
total = [0] * len(names)
for path in sys.argv[1:]:
    values = struct.unpack('<%dQ' % len(names), open(path, 'rb').read()[:8 * len(names)])
    print(path)
    for name, value in zip(names, values):
        print('  %-55s %12d' % (name, value))
    total = [a + b for a, b in zip(total, values)]
print('sum')
for name, value in zip(names, total):
    print('  %-55s %12d' % (name, value))
exact = total[5] + total[6]
print('rows given the exact check: %d of %d, %.4f%%; of the rows left by a batch, %.3f%%' % (exact, total[1], 100.0 * exact / total[1], 100.0 * exact / total[2]))
