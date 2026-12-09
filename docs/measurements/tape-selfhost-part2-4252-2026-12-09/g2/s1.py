# s1.py: tape_cc_global_symbol loads the kinds where it uses them, not at its top.
import sys
p = sys.argv[1] + '/src/buster/compiler/c_tape_cc.c'
s = open(p).read()
a = "    const uint32_t kinds = attributes->kinds | spec->attributes.kinds;\n    const bool block = cc->scope_depth != 0;\n"
assert s.count(a) == 1; s = s.replace(a, "    const bool block = cc->scope_depth != 0;\n")
b = "((flags & ~BUSTER_TAPE_KIND_FLAGS) != 0 || (kinds & (BUSTER_TAPE_KIND_OTHER | ~cc->sym_kinds[sym])) != 0 ||"
assert s.count(b) == 1; s = s.replace(b, "((flags & ~BUSTER_TAPE_KIND_FLAGS) != 0 || ((attributes->kinds | spec->attributes.kinds) & (BUSTER_TAPE_KIND_OTHER | ~cc->sym_kinds[sym])) != 0 ||")
c = "    if (__builtin_expect(kinds != 0, 0))\n    {\n        cc->sym_kinds[sym] |= kinds;\n    }\n"
assert s.count(c) == 1; s = s.replace(c, "    const uint32_t kinds = attributes->kinds | spec->attributes.kinds;\n" + c)
open(p, 'w').write(s)
