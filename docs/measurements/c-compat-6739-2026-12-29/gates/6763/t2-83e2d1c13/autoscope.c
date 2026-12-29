// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE < 1 || BUSTER_CASE > 12
#error "define BUSTER_CASE as 1 through 12"
#endif
#if BUSTER_CASE == 9
static int count;
static void bump(void) { ++count; }
static void (*volatile caller)(void) = bump;
#endif
int main(void)
{
#if BUSTER_CASE == 1
    auto v = ({ if (1) { int inner = 1; (void)inner; } int v = 2; v; });
    return v != 2;
#elif BUSTER_CASE == 2
    auto v = ({ int a = ({ int v = 1; v; }), v = 2; a + v; });
    return v != 3;
#elif BUSTER_CASE == 3
    auto v = ({ for (int v = 0; v < 1; ++v) if (1) { ++v; } int v = 2; v; });
    return v != 2;
#elif BUSTER_CASE == 4
    auto v = ({ { int z = 0; (void)z; } typedef int v; (v)5; });
    return v != 5;
#elif BUSTER_CASE == 5
    auto v = ({ if (0) {} else {} int v = 4; v; });
    return v != 4;
#elif BUSTER_CASE == 6
    auto v = ({ while (0) {} int v = 5; v; });
    return v != 5;
#elif BUSTER_CASE == 7
    auto v = ({ int b = 0; do { int v = 1; b += v; } while (0); int v = 8; b + v; });
    return v != 9;
#elif BUSTER_CASE == 8
    auto v = ({ int a = ({ int b = ({ int v = 3; v; }); b; }), v = 4; a * v; });
    return v != 12;
#elif BUSTER_CASE == 9
    auto (pp) = &caller;
    (*pp)();
    (*pp)();
    return count != 2;
#elif BUSTER_CASE == 10
    auto v = ({ if (1) { int v = 1; (void)v; } int v = 8; v; });
    return v != 8;
#elif BUSTER_CASE == 11
    auto v = ({ for (int v = 0; v < 1; ++v) { (void)v; } int v = 5; v; });
    return v != 5;
#elif BUSTER_CASE == 12
    auto v = ({ for (int v = 0; v < 1; ++v) if (v == 0) { ++v; } else { ++v; } int v = 6; v; });
    return v != 6;
#endif
}
