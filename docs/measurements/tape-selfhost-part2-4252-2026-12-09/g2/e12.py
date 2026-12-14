# e12.py: the sym_kinds record's shapes on 95d0cb1a3: e1, the hint dropped; e2, the store unconditional.
import sys
r, v = sys.argv[1], sys.argv[2]
p = r + '/src/buster/compiler/c_tape_cc.c'
s = open(p).read()
b = "    if (__builtin_expect(kinds != 0, 0))\n    {\n        cc->sym_kinds[sym] |= kinds;\n    }\n"
assert s.count(b) == 1
n = "    if (kinds != 0)\n    {\n        cc->sym_kinds[sym] |= kinds;\n    }\n" if v == "e1" else "    cc->sym_kinds[sym] |= kinds;\n"
open(p, 'w').write(s.replace(b, n))
