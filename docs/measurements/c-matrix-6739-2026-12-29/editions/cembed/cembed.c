// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 #embed and __has_embed conformance controls, one per BUSTER_CASE 1..16.
// Compile beside sibling data.bin {65, 66, 67, 68} and empty.bin fixtures.

#if BUSTER_CASE == 1
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin"
    };
    return sizeof bytes != 4 || bytes[0] != 65 || bytes[1] != 66 || bytes[2] != 67 || bytes[3] != 68;
}

#elif BUSTER_CASE == 2
int main(void)
{
    static const unsigned char bytes[] = {
        0,
#embed "empty.bin"
    };
    return sizeof bytes != 1 || bytes[0] != 0;
}

#elif BUSTER_CASE == 3
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" limit(2)
    };
    return sizeof bytes != 2 || bytes[0] != 65 || bytes[1] != 66;
}

#elif BUSTER_CASE == 4
int main(void)
{
    static const unsigned char bytes[] = {
        9,
#embed "data.bin" limit(0)
    };
    return sizeof bytes != 1 || bytes[0] != 9;
}

#elif BUSTER_CASE == 5
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" prefix(7,)
    };
    return sizeof bytes != 5 || bytes[0] != 7 || bytes[1] != 65 || bytes[2] != 66 || bytes[3] != 67 || bytes[4] != 68;
}

#elif BUSTER_CASE == 6
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" suffix(,9)
    };
    return sizeof bytes != 5 || bytes[0] != 65 || bytes[1] != 66 || bytes[2] != 67 || bytes[3] != 68 || bytes[4] != 9;
}

#elif BUSTER_CASE == 7
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" prefix(1, 2,) suffix(,3, 4)
    };
    return sizeof bytes != 8 || bytes[0] != 1 || bytes[1] != 2 || bytes[2] != 65 || bytes[3] != 66 || bytes[4] != 67 || bytes[5] != 68 || bytes[6] != 3 || bytes[7] != 4;
}

#elif BUSTER_CASE == 8
int main(void)
{
    static const unsigned char bytes[] = {
#embed "empty.bin" if_empty(42)
    };
    return sizeof bytes != 1 || bytes[0] != 42;
}

#elif BUSTER_CASE == 9
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" if_empty(42)
    };
    return sizeof bytes != 4 || bytes[0] != 65 || bytes[1] != 66 || bytes[2] != 67 || bytes[3] != 68;
}

#elif BUSTER_CASE == 10
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" limit(0) if_empty(42)
    };
    return sizeof bytes != 1 || bytes[0] != 42;
}

#elif BUSTER_CASE == 11
#define BUSTER_DATA "data.bin"
int main(void)
{
    static const unsigned char bytes[] = {
#embed BUSTER_DATA
    };
    return sizeof bytes != 4 || bytes[0] != 65 || bytes[1] != 66 || bytes[2] != 67 || bytes[3] != 68;
}

#elif BUSTER_CASE == 12
#define BUSTER_LIMIT 2
int main(void)
{
    static const unsigned char bytes[] = {
#embed "data.bin" limit(BUSTER_LIMIT)
    };
    return sizeof bytes != 2 || bytes[0] != 65 || bytes[1] != 66;
}

#elif BUSTER_CASE == 13
int main(void)
{
#ifndef __has_embed
    const int result = 2;
#elif __has_embed("data.bin") == 1
    const int result = 0;
#else
    const int result = 1;
#endif
    return result;
}

#elif BUSTER_CASE == 14
int main(void)
{
#ifndef __has_embed
    const int result = 2;
#elif __has_embed("empty.bin") == 2
    const int result = 0;
#else
    const int result = 1;
#endif
    return result;
}

#elif BUSTER_CASE == 15
int main(void)
{
#ifndef __has_embed
    const int result = 2;
#elif __has_embed("__buster_missing_6739.bin") == 0
    const int result = 0;
#else
    const int result = 1;
#endif
    return result;
}

#elif BUSTER_CASE == 16
int main(void)
{
#if !defined(__STDC_EMBED_FOUND__) || !defined(__STDC_EMBED_EMPTY__) || !defined(__STDC_EMBED_NOT_FOUND__)
    const int result = 1;
#elif __STDC_EMBED_NOT_FOUND__ != 0 || __STDC_EMBED_FOUND__ != 1 || __STDC_EMBED_EMPTY__ != 2
    const int result = 1;
#else
    const int result = 0;
#endif
    return result;
}

#else
#error "BUSTER_CASE must be defined to 1..16"
#endif
