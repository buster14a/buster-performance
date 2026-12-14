#!/usr/bin/env python3
# add-gate.py TREE: insert gate.c (#4356's gate, not for merge) into TREE's foreign_debug_test.c and its hook
# (BUSTER_DEBUG_GATE=1) into foreign_test.c.
import os, sys
tree = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
gate = open(os.path.join(here, 'gate.c')).read()
p = os.path.join(tree, 'src/buster/compiler/foreign_debug_test.c')
s = open(p).read()
anchor = 'static bool foreign_debug_test(const char* directory'
assert s.count(anchor) == 1
s = s.replace(anchor, gate + anchor)
open(p, 'w').write(s)
p = os.path.join(tree, 'src/buster/compiler/foreign_test.c')
s = open(p).read()
anchor = '        passed = foreign_test_programs(seed, functions, cross_check, directory, &system, &arena) && passed;\n'
assert s.count(anchor) == 1
s = s.replace(anchor, '        if (getenv("BUSTER_DEBUG_GATE") != 0)\n        {\n            foreign_debug_gate(directory, &arena);\n        }\n' + anchor)
open(p, 'w').write(s)
