#!/usr/bin/env python3
# read2.py FILE: the atom passes' and the unwind tables' census counters.
import struct, sys
v = struct.unpack('<64Q', open(sys.argv[1], 'rb').read()[:512])
print(f'count: blocks {v[0]}, atoms {v[1]}; taken {v[2]} blocks, {v[3]} atoms; blocks with saved positions {v[4]}; blocks the vectors would take {v[5]}')
print(f'  blocks they would not: {v[0]-v[5]}, {v[6]} atoms, {v[7]} of a class no block takes; with a bound atom {v[42]}; one key, no such class or bound atom {v[43]}')
print('  by keys (class and alignment) 1..16: ' + ' '.join(str(v[8+i]) for i in range(1, 17)))
print('  by lanes of a class no block takes 0..16: ' + ' '.join(str(v[25+i]) for i in range(0, 17)))
print(f'place: blocks {v[56]}, atoms {v[57]}; taken {v[58]} blocks, {v[59]} atoms; atoms from saved positions {v[60]}')
print(f'unwind: atoms {v[44]}, walked {v[45]}; FDEs by vectors {v[46]}, by the walk {v[47]}')
print(f'  walked atoms: no fixup {v[48]}, a fixup that is not PC32 {v[49]}, more than one CIE {v[50]}, fixups other than its FDEs\' {v[53]}, other {v[51]}, refused {v[52]}; their bytes {v[54]}, fixups {v[55]}')
