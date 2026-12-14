#!/usr/bin/env python3
# Prints a ticks file (ticks_patch.py): kind, bin, calls, rows, ticks.
import struct, sys
data = open(sys.argv[1], 'rb').read()
values = struct.unpack('<54Q', data[:432])
for kind in range(3):
    for b in range(6):
        calls, rows, ticks = values[(kind * 6 + b) * 3:(kind * 6 + b) * 3 + 3]
        print(kind, b, calls, rows, ticks)
