# p13.py: p1 and p3 together (the kinds update and the sym_kinds record deleted), for additivity.
import sys
r = sys.argv[1]
p = r + '/src/buster/compiler/c_tape_types.c'
s = open(p).read()
a = "                        attributes->kinds |= tape_attribute_kind(action);\n"
assert s.count(a) == 1; open(p, 'w').write(s.replace(a, ""))
p = r + '/src/buster/compiler/c_tape_cc.c'
s = open(p).read()
b = "    if (__builtin_expect(kinds != 0, 0))\n    {\n        cc->sym_kinds[sym] |= kinds;\n    }\n"
assert s.count(b) == 1; open(p, 'w').write(s.replace(b, ""))
