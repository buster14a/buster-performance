#!/usr/bin/env python3
# nm_macro.c and nm_plain.c: a table of 10,000 rows of ten uses of NM(x) (`, x`, as Zydis's ZYDIS_NOTMIN(x)), and the
# same table written out. Their difference in a compile is what 100,000 plain plan uses cost, their lexing included.
rows = 10000
a = ['#define NM(x) , x', 'static const long T[][11] = {']
b = ['static const long T[][11] = {']
for i in range(rows):
    a.append('  { %d NM(1) NM(2) NM(0x3) NM(4) NM(5) NM(6) NM(7) NM(8) NM(9) NM(10) },' % i)
    b.append('  { %d , 1 , 2 , 0x3 , 4 , 5 , 6 , 7 , 8 , 9 , 10 },' % i)
a.append('};')
b.append('};')
a.append('long run(void) { return T[%d][1]; }' % (rows - 1))
b.append('long run(void) { return T[%d][1]; }' % (rows - 1))
open('nm_macro.c', 'w').write('\n'.join(a) + '\n')
open('nm_plain.c', 'w').write('\n'.join(b) + '\n')
