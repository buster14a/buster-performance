#!/usr/bin/env python3
# read.py FILE: the references pass's census counters.
import struct, sys
v = struct.unpack('<64Q', open(sys.argv[1], 'rb').read()[:512])
print(f'blocks {v[0]}, symbols {v[1]}; taken by the vector block: {v[2]} blocks, {v[3]} symbols; one at a time: {v[0]-v[2]} blocks, {v[1]-v[3]} symbols')
print(f'lanes undefined or past the limit {v[4]}, TLS {v[5]}, IFUNC {v[6]}')
names = ['none', 'undefined', 'TLS', 'undefined+TLS', 'IFUNC', 'undefined+IFUNC', 'TLS+IFUNC', 'all three']
print('blocks by reason: ' + ', '.join(f'{names[i]} {v[8+i]} ({v[16+i]} symbols)' for i in range(8) if v[8+i]))
print('untaken blocks by exceptional lanes 1..16: ' + ' '.join(str(v[24+i]) for i in range(1, 17)))
print(f'symbols in the one-at-a-time loop: plain {v[41]}, symbolic {v[42]}, relaxed {v[43]}, executable_reference {v[44]}')
print(f'executable_reference by kind: TLS atom {v[48]}, absolute {v[49]}, linker-named {v[50]}, undefined {v[51]}, other {v[52]}')
