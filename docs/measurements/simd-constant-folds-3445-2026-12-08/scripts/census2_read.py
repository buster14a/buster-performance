#!/usr/bin/env python3
# census2_read.py FILE...: each scalar floating fold census file's counters.
import struct, sys
ops = ['fadd', 'fsub', 'fmul', 'fdiv', 'fcmp']
for path in sys.argv[1:]:
    v = struct.unpack('<20Q', open(path, 'rb').read()[:160])
    print(path)
    calls = folded = 0
    for o, name in enumerate(ops):
        for w, width in enumerate((32, 64)):
            n, f = v[o * 4 + w * 2: o * 4 + w * 2 + 2]
            calls += n; folded += f
            if n: print('  %s f%d: %8d calls, %8d folded' % (name, width, n, f))
    print('  scalar floating fold calls %d, folded %d' % (calls, folded))
