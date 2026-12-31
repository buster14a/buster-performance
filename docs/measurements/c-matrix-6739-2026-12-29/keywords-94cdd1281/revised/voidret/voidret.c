// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Constraint violations. Compile only. Each return expression has void type.
extern void end_step(void);
struct pair { int i; int j; };
union item { int i; float f; };
#if BUSTER_CASE == 1
_Bool value(void) { return end_step(); }
#elif BUSTER_CASE == 2
signed char value(void) { return end_step(); }
#elif BUSTER_CASE == 3
unsigned short value(void) { return end_step(); }
#elif BUSTER_CASE == 4
int value(void) { return end_step(); }
#elif BUSTER_CASE == 5
unsigned long long value(void) { return end_step(); }
#elif BUSTER_CASE == 6
float value(void) { return end_step(); }
#elif BUSTER_CASE == 7
double value(void) { return end_step(); }
#elif BUSTER_CASE == 8
long double value(void) { return end_step(); }
#elif BUSTER_CASE == 9
int *value(void) { return end_step(); }
#elif BUSTER_CASE == 10
void *value(void) { return end_step(); }
#elif BUSTER_CASE == 11
void (*value(void))(void) { return end_step(); }
#elif BUSTER_CASE == 12
struct pair value(void) { return end_step(); }
#elif BUSTER_CASE == 13
union item value(void) { return end_step(); }
#elif BUSTER_CASE == 14
struct pair value(void) { return ({ end_step(); }); }
#elif BUSTER_CASE == 15
float value(int k) { return k ? end_step() : (void)0; }
#elif BUSTER_CASE == 16
double _Complex value(void) { return (void)0; }
#else
#error "define BUSTER_CASE"
#endif
