// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if WAY == 0
__attribute__((ms_abi)) int ms(int x);
int direct(int a){return ms(a);}
#elif WAY == 1
typedef int (__attribute__((ms_abi)) *Fn)(int);
int indirect(Fn ms, int a){return ms(a);}
#elif WAY == 2
typedef int __attribute__((__ms_abi__)) Ms(int);
int indirect(Ms *ms, int a){return ms(a);}
#elif WAY == 3
int f(int x);
int __attribute__((ms_abi)) other(int x){return f(x);}
#elif WAY == 4
int indirect(int (__attribute__((ms_abi)) *ms)(int), int a){return ms(a);}
#endif
