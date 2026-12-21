#!/usr/bin/env python3
# Design oracles for buster docs/c-semantics-bytes.md: small translation units whose validity a scope map or a
# pointer check built from the document must reproduce. Each is compiled with -std=c17 -pedantic-errors -fsyntax-only.
#
#   python3 oracles.py clang
#   python3 oracles.py gcc
import subprocess
import sys

CC = sys.argv[1]
ORACLES = [
    # Scopes that no brace opens or closes (C17 6.8.4p3, 6.8.5p5, 6.2.1p4).
    ("unbraced for restores the typedef", "typedef int T; void f(void){ for (int T = 0; T < 1; ++T) ; T x; (void)x; }", True),
    ("the for's name hides the typedef in its body", "typedef int T; void f(void){ for (int T = 0; T < 1; ++T) { T x; (void)x; } }", False),
    ("the for's name hides the typedef in an unbraced body", "typedef int T; void f(void){ for (int T = 0; T < 1; ++T) (void)(T + 1); T x; (void)x; }", True),
    ("an unbraced body cannot use the hidden typedef as a type", "typedef int T; void f(void){ for (int T = 0; T < 1; ++T) (void)sizeof(T *); }", False),
    ("if, unbraced for, else", "typedef int T; void f(int c){ if (c) for (int T = 0; T < 1; ++T) ; else { T y = 0; (void)y; } T x; (void)x; }", True),
    ("a parameter hides the typedef in the body", "typedef int T; int f(int T){ T x; return 0; }", False),
    ("a parameter's scope ends with the function", "typedef int T; int f(int T){ return T + 1; } T g;", True),
    ("a prototype's parameter scope ends with the declarator", "typedef int T; int f(int T); T g;", True),
    ("a braced block restores the typedef", "typedef int T; void f(void){ { int T = 0; (void)T; } T x; (void)x; }", True),
    # Pointers: compatibility ignores the pointed-to types' own qualifiers; completeness and direction are separate.
    ("relational comparison across a qualifier", "int f(int *p, const int *q){ return p < q; }", True),
    ("equality across a qualifier", "int f(int *p, const volatile int *q){ return p == q; }", True),
    ("subtraction across a qualifier", "long f(int *p, const int *q){ return p - q; }", True),
    ("a qualifier one level down is not ignored", "int f(int **p, const int **q){ return p < q; }", False),
    ("relational comparison of pointers to an incomplete type", "struct S; int f(struct S *p, struct S *q){ return p < q; }", True),
    ("subtraction needs a complete type", "struct S; long f(struct S *p, struct S *q){ return p - q; }", False),
    ("assignment may add a qualifier", "void f(int *p, const int *q){ q = p; (void)q; }", True),
    ("assignment may not drop one", "void f(int *p, const int *q){ p = q; (void)p; }", False),
    ("distinct pointed-to types", "int f(int *p, long *q){ return p < q; }", False),
]
bad = 0
for name, src, want in ORACLES:
    p = subprocess.run([CC, "-std=c17", "-pedantic-errors", "-fsyntax-only", "-x", "c", "-"], input=(src + "\n").encode(), capture_output=True)
    ok = p.returncode == 0
    if ok != want:
        bad += 1
        print("MISMATCH %s: accepted %s, expected %s\n%s" % (name, ok, want, p.stderr.decode()[:300]))
print("%s: %d oracles, %d mismatches" % (CC, len(ORACLES), bad))
sys.exit(1 if bad else 0)
