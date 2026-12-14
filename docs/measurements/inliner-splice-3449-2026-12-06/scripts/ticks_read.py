#!/usr/bin/env python3
# ticks_read.py FILE: route, bin, calls, rows, ticks.
import struct, sys
d = open(sys.argv[1], 'rb').read()
v = struct.unpack('<%dQ' % (len(d) // 8), d)
for route in range(3):
    for b in range(6):
        c, r, t = v[(route * 6 + b) * 3:(route * 6 + b) * 3 + 3]
        print(route, b, c, r, t)
