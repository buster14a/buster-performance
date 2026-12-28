// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
extern long unprototyped();
extern long integer_only();
extern long fixed(double, int);
extern long variadic(int, ...);
typedef long (*Old)();
typedef long (*Fixed)(double, int);
typedef long (*Var)(int, ...);

long old_direct(float a, short b) { return unprototyped(a, b); }
long old_int(signed char a) { return integer_only(a); }
long old_indirect(Old fn, float a, short b) { return fn(a, b); }
long fixed_direct(float a, short b) { return fixed(a, b); }
long fixed_indirect(Fixed fn, float a, short b) { return fn(a, b); }
long var_direct(float a, short b) { return variadic(42, a, b); }
long var_indirect(Var fn, float a, short b) { return fn(42, a, b); }
