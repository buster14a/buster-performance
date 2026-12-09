#!/usr/bin/env python3
# census_read.py FILE...: each census file's counters.
import struct, sys
classes = ['floating add/sub/mul/div', 'floating compare', 'FMA', 'conversion', 'bitwise', 'select', 'shift', 'integer arithmetic (the batch)', 'integer compare (the batch)']
for path in sys.argv[1:]:
    data = open(path, 'rb').read()
    v = struct.unpack('<%dQ' % (len(classes) * 12 + 2), data[:8 * (len(classes) * 12 + 2)])
    print(path)
    calls = 0
    for c, name in enumerate(classes):
        for w, width in enumerate((8, 16, 32, 64)):
            n, folded, lanes = v[c * 12 + w * 3: c * 12 + w * 3 + 3]
            calls += n
            if n: print('  %-32s %2d-bit lanes: %8d calls, %8d folded, %9d lanes' % (name, width, n, folded, lanes))
    print('  fold calls %d; transfers of vector instructions %d; functions with vector storage %d' % (calls, v[-2], v[-1]))
