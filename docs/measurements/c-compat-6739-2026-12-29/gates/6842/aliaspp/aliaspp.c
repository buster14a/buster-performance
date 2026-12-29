/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
#if BUSTER_CASE == 1
#define __alignof(x) 7
int main(void) { return __alignof(long) != 7; }
#elif BUSTER_CASE == 2
#define __alignof(x) 9
#undef __alignof
int main(void) { return __alignof(long) != 8; }
#elif BUSTER_CASE == 3
#define A(x) __alignof(x)
int main(void) { return A(short) != 2; }
#elif BUSTER_CASE == 4
#define JOIN(x,y) x##y
int main(void) { return JOIN(__ali,gnof)(int) != 4; }
#elif BUSTER_CASE == 5
#define WRAP(x) x(unsigned long)
int main(void) { return WRAP(__alignof) != 8; }
#elif BUSTER_CASE == 6
#define SHOW(x) #x
int main(void) { return sizeof(SHOW(__alignof)) != 10; }
#elif BUSTER_CASE == 7
#define __alignof __alignof__
int main(void) { return __alignof(long double) != 16; }
#elif BUSTER_CASE == 8
int main(void) { int alignof_f = 3; return __alignof(alignof_f++) != 4 || alignof_f != 3; }
#else
#error "define BUSTER_CASE"
#endif
