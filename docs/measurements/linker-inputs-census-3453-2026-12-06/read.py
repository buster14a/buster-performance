#!/usr/bin/env python3
# read.py FILE: the importer's census: each reader's inputs by the route that read them.
import struct, sys
v = struct.unpack('<64Q', open(sys.argv[1], 'rb').read()[:512])
for name, base in (('objects', 0), ('whole archives', 4), ('archive indexes', 8), ('libraries', 12)):
    print(f'{name}: vector {v[base]} ({v[base + 2]} bytes), scalar {v[base + 1]} ({v[base + 3]} bytes)')
print(f'foreign objects\' headers: vector {v[16]}, exact {v[17]}')
print(f'foreign symbols: by vector {v[20]}, one at a time {v[21]}, in {v[22]} of {v[23]} stretches')
print(f'foreign debug relocations: batches by vector {v[24]} ({v[26]} relocations), one at a time {v[25]} ({v[27]})')
print(f'bind: pieces joined as blocks {v[28]}, a record at a time {v[29]}')
