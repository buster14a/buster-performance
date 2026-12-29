// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#define S_(x) #x
#define S(x) S_(x)
const char *name = S(1'2'3);
