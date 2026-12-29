// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Translation only.
#if BUSTER_CASE == 1
#define F(x) 1'2 + #not_a_param
#elif BUSTER_CASE == 2
#define G 1'2 + ##
#elif BUSTER_CASE == 3
#define H(x) 1'2 + ##
#elif BUSTER_CASE == 4
#define J(x) 1'\
2 + #not_a_param
#elif BUSTER_CASE == 5
#define K(x) 1'2 + #
#elif BUSTER_CASE == 6
#define L(x) 1'e+2 + #bad
#else
#error Select BUSTER_CASE
#endif
int probe;
