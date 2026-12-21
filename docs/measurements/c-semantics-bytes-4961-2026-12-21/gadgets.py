#!/usr/bin/env python3
# Three NOR-gate gadgets in C, each checked against a circuit's truth table by asking a compiler whether a
# probe translation unit is valid (buster docs/c-semantics-bytes.md, "The ordered residue").
#
#   python3 gadgets.py clang
#   python3 gadgets.py gcc
#
# The circuit is g1 = NOR(a, b), g2 = NOR(g1, a), g3 = NOR(g2, g1): it has fan-out, a wire used after it was
# killed, and a gate killed by both of its inputs. For each of the four inputs and each gate the script emits:
#   1. the typedef-name gadget: a wire is `typedef _Bool w;` (true) or `_Bool w(_Bool);` (false), and the gate is
#      `a((g)(a)); b((g)(b));` in a block nested in the one that declares `typedef _Bool g;`. A probe that is valid
#      only if g is a type, and one valid only if g is a function, must be accepted exactly as the truth table says.
#   2. the sizeof gadget: a wire is `char w[2]` (true) or `char w[1]` (false), the gate is
#      `char g[1 + (sizeof a == 1 && sizeof b == 1)];`, checked by _Static_assert.
#   3. the preprocessor gadget: a wire is a defined (true) or undefined (false) macro, the gate is
#      `#if !defined(a) && !defined(b)` / `#define g` / `#endif`, checked by #error.
# It prints the number of probes whose acceptance differs from the truth table; 0 is the expected output.
import itertools
import subprocess
import sys

CC = sys.argv[1]


def accepted(src):
    p = subprocess.run([CC, "-std=c17", "-pedantic-errors", "-fsyntax-only", "-w", "-x", "c", "-"], input=src.encode(), capture_output=True)
    return p.returncode == 0, p.stderr.decode()


def truth(a, b):
    g1 = not (a or b)
    g2 = not (g1 or a)
    g3 = not (g2 or g1)
    return g1, g2, g3


bad = 0
probes = 0
for a, b in itertools.product([0, 1], repeat=2):
    want = truth(a, b)
    inputs = "".join(("typedef _Bool %s;\n" % n) if v else ("_Bool %s(_Bool);\n" % n) for n, v in (("a", a), ("b", b)))
    body = "a((g1)(a)); b((g1)(b)); g1((g2)(g1)); a((g2)(a)); g2((g3)(g2)); g1((g3)(g1));"
    for i, name in enumerate(("g1", "g2", "g3")):
        for guess in (0, 1):
            if guess:
                probe = "{ %s probe_var; (void)probe_var; }" % name
            else:
                probe = "{ _Bool (*probe_fp)(_Bool) = %s; (void)probe_fp; }" % name
            src = inputs + "void circuit(void){ typedef _Bool g1, g2, g3; { %s %s } }\n" % (body, probe)
            ok, err = accepted(src)
            probes += 1
            if ok != (guess == want[i]):
                bad += 1
                print("typedef gadget", a, b, name, guess, ok, err[:300])
    inputs = "char a[%d]; char b[%d];\n" % (1 + a, 1 + b)
    body = ("char g1[1 + (sizeof a == 1 && sizeof b == 1)]; char g2[1 + (sizeof g1 == 1 && sizeof a == 1)];"
            "char g3[1 + (sizeof g2 == 1 && sizeof g1 == 1)];")
    for i, name in enumerate(("g1", "g2", "g3")):
        for guess in (0, 1):
            src = inputs + body + "_Static_assert(sizeof %s == %d, \"x\");\n" % (name, 1 + guess)
            ok, err = accepted(src)
            probes += 1
            if ok != (guess == want[i]):
                bad += 1
                print("sizeof gadget", a, b, name, guess, ok, err[:300])
    inputs = ("#define a\n" if a else "") + ("#define b\n" if b else "")
    body = ("#if !defined(a) && !defined(b)\n#define g1\n#endif\n#if !defined(g1) && !defined(a)\n#define g2\n#endif\n"
            "#if !defined(g2) && !defined(g1)\n#define g3\n#endif\n")
    for i, name in enumerate(("g1", "g2", "g3")):
        for guess in (0, 1):
            src = inputs + body + "#if %sdefined(%s)\n#error wrong\n#endif\nint unit;\n" % ("!" if guess else "", name)
            ok, err = accepted(src)
            probes += 1
            if ok != (guess == want[i]):
                bad += 1
                print("preprocessor gadget", a, b, name, guess, ok, err[:300])
print("%s: %d probes, %d mismatches" % (CC, probes, bad))
sys.exit(1 if bad else 0)
