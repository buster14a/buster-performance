// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C17 6.10.1 conditional inclusion controls for Linux x86-64 LP64; select -DBUSTER_CASE=1..16. */
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE as an integer from 1 to 16"
#elif BUSTER_CASE == 1
#define BUSTER_ZERO 0
#if defined BUSTER_ZERO && defined(BUSTER_ZERO) && !defined BUSTER_ABSENT && !defined(BUSTER_ABSENT)
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 2
#define BUSTER_A BUSTER_B
#if defined(BUSTER_A) && !defined BUSTER_B
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 3
#if 0
int main(void) { return 1; }
#elif 1
int main(void) { return 0; }
#elif 1
int main(void) { return 1; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 4
#if 1
# if 0
int main(void) { return 1; }
# elif 1
int main(void) { return 0; }
# else
int main(void) { return 1; }
# endif
#endif
#elif BUSTER_CASE == 5
#if 0
# if 1
int main(void) { return 1; }
# endif
#elif 1
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 6
#if 0 && (1 / 0)
int main(void) { return 1; }
#elif 1 && 2 > 1
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 7
#if (1 || (1 / 0)) && !(0 || 0)
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 8
#if (1 ? 7 : 1 / 0) == 7 && (0 ? 1 / 0 : 9) == 9
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 9
#if (0u - 1u) == 0xffffffffffffffffu && ~0u == 0xffffffffffffffffu
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 10
#if (-9223372036854775807 - 1) / 2 == -4611686018427387904 && -7 / 2 == -3 && -7 % 2 == -1
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 11
#if -1 == 0u - 1u && (-1 < 0u) == 0 && (-2 < 1u) == 0 && (-2 > 1u) == 1
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 12
#if 0xffffffffffffffffu / 3u == 0x5555555555555555u && 0xffffffffffffffffu % 3u == 0
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 13
#if '0' < '1' && '9' - '0' == 9 && '5' - '0' == 5
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 14
#if '\0' == 0 && '\n' != 0 && '\x41' == 65 && '\101' == 65
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 15
#define BUSTER_ADD(a, b) ((a) + (b))
#define BUSTER_TWICE(x) BUSTER_ADD(x, x)
#if BUSTER_TWICE(BUSTER_ADD(2, 3)) == 10
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#elif BUSTER_CASE == 16
#define BUSTER_EMPTY
#define BUSTER_ONE 1
#define BUSTER_EXPR BUSTER_EMPTY BUSTER_ONE + BUSTER_ONE
#if BUSTER_EXPR == 2
int main(void) { return 0; }
#else
int main(void) { return 1; }
#endif
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
