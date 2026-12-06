#!/usr/bin/env python3
# unwind-read.py FILE: the unwind writer census's counters.
import struct, sys
v = struct.unpack('<64Q', open(sys.argv[1], 'rb').read()[:512])
print('unwind_write calls', v[32], 'of 1 function', v[33], '2-8', v[34], '9-64', v[35], '65+', v[36])
print('functions', v[0])
for k, name in [(1, 'template (vector)'), (2, 'fixed, frame pointer'), (3, 'fixed, tail calls'), (4, 'fixed, open only'), (5, 'row program')]:
    print('  %-22s %8d functions %10d FDE bytes' % (name, v[k], v[5 + k]))
print('row programs: rows', v[11], 'by rows 1-4, 5-8, 9-16, 17-32, 33-64, 65-128, 129+:', list(v[16:23]))
print('fixed exact: tails', v[12], 'pointer with tails', v[13], 'open', v[14], 'by tails 0,1,2,3,4-8,9-16,17+:', list(v[24:31]))
