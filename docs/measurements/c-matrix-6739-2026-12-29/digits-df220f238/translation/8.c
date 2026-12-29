// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#define JOIN(a,b) a ## b
int a = JOIN(0x,1'f'a);
