// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Macro replacement tokens and quotes can be adjacent.
#define STR(x) #x
#if BUSTER_CASE == 1
#define M(x) 1'2 + '#'
int test(void) { return M(0) != 12 + '#'; }
#elif BUSTER_CASE == 2
#define M(x) 1'\
2 + '#'
int test(void) { return M(0) != 12 + '#'; }
#elif BUSTER_CASE == 3
#define M(x) 1'2 + '#' + x
int test(void) { return M(4) != 16 + '#'; }
#elif BUSTER_CASE == 4
#define M ' '1'2 /*
*/
int test(void) { return 0; }
#elif BUSTER_CASE == 5
#define M '\n'1'2 /*
*/
int test(void) { return 0; }
#elif BUSTER_CASE == 6
#define M ' '1'2 /*
#if 1
*/
int test(void) { return 0; }
#elif BUSTER_CASE == 7
int test(void) { return __builtin_strcmp(STR(' '1'L"b"), "' '1'L\"b\"") != 0; }
#elif BUSTER_CASE == 8
int test(void) { return __builtin_strcmp(STR(' 1'L"b"), "' 1'L\"b\"") != 0; }
#elif BUSTER_CASE == 9
int test(void) { return __builtin_strcmp(STR(' 1'u8"b"), "' 1'u8\"b\"") != 0; }
#elif BUSTER_CASE == 10
int test(void) { return __builtin_strcmp(STR('\n'1'u"b"), "'\\n'1'u\"b\"") != 0; }
#elif BUSTER_CASE == 11
int test(void) { return __builtin_strcmp(STR(' '1'U"b"), "' '1'U\"b\"") != 0; }
#elif BUSTER_CASE == 12
int test(void) { return __builtin_strcmp(STR(1'e+2), "1'e+2") != 0; }
#elif BUSTER_CASE == 13
int test(void) { return __builtin_strcmp(STR(1'2 L"b"), "1'2 L\"b\"") != 0; }
#elif BUSTER_CASE == 14
int test(void) { return __builtin_strcmp(STR(1'2 1'3), "1'2 1'3") != 0; }
#elif BUSTER_CASE == 15
#define Q(x) #x "1'2" "#"
int test(void) { return __builtin_strcmp(Q(1'2), "1'21'2#") != 0; }
#elif BUSTER_CASE == 16
#define A(x) 1'2 + (x) /* '#' */ + '#'
int test(void) { return A(1) != 13 + '#'; }
#else
#error Select BUSTER_CASE
#endif
int main(void) { return test(); }
