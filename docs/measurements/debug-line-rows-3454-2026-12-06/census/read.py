#!/usr/bin/env python3
# read.py FILE: the line program census's counters.
import struct, sys
v = struct.unpack('<64Q', open(sys.argv[1], 'rb').read()[:512])
print('functions', v[0], 'rows', v[1])
print('special rows', v[2], 'rows in groups of four', v[3], 'rows written one at a time', v[4], 'of them the body row', v[5], 'after a file change', v[6])
print('line delta outside [-5,8]', v[8], 'pc delta over 17', v[9], 'pc delta over 127', v[10], 'line delta outside [-64,63]', v[11])
print('groups', v[12], 'all special', v[13])
names = ['0', '1', '2', '3', '4', '5-8', '9-16', '17-32', '33-64', '65-256', '257+']
print('rows per function:', ', '.join('%s: %d' % (names[i], v[16 + i]) for i in range(11)))
names = ['none', '0', '1', '2', '3', '4', '5', '6+']
print('body row:', ', '.join('%s: %d' % (names[i], v[32 + i]) for i in range(8)))
