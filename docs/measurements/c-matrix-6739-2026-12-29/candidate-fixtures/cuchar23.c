// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 UTF-8 character constant controls. Compile one case with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
int main(void)
{
    const int ok = u8'A' == 0x41 && _Generic(u8'A', unsigned char: 1, default: 0);
    return !ok;
}
#elif BUSTER_CASE == 2
int main(void)
{
    return _Generic(u8'z',
        unsigned char: 0,
        char: 1,
        signed char: 2,
        int: 3,
        default: 4);
}
#elif BUSTER_CASE == 3
int main(void)
{
    const int first = u8'\n' == 10 && u8'\t' == 9 && u8'\r' == 13;
    const int second = u8'\0' == 0 && u8'\a' == 7 && u8'\b' == 8;
    return !(first && second && u8'\f' == 12 && u8'\v' == 11);
}
#elif BUSTER_CASE == 4
int main(void)
{
    const int ok = u8'\\' == 0x5c && u8'\'' == 0x27 && u8'\"' == 0x22 && u8'\?' == 0x3f;
    return !ok;
}
#elif BUSTER_CASE == 5
int main(void)
{
    const int values = u8'\x00' == 0 && u8'\x0a' == 10 && u8'\x41' == 65;
    const int type = _Generic(u8'\x41', unsigned char: 1, default: 0);
    return !(values && type && u8'\x7f' == 127 && u8'\x7F' == 127);
}
#elif BUSTER_CASE == 6
int main(void)
{
    const int values = u8'\0' == 0 && u8'\1' == 1 && u8'\101' == 65;
    const int type = _Generic(u8'\101', unsigned char: 1, default: 0);
    return !(values && type && u8'\177' == 127);
}
#elif BUSTER_CASE == 7
int main(void)
{
    const int prefixes = u8'A' == 'A' && u8'A' == u'A' && u8'A' == U'A' && u8'A' == L'A';
    const int values = u8'A' == 65 && 'A' == 65 && u'A' == 65 && U'A' == 65 && L'A' == 65;
    return !(prefixes && values);
}
#elif BUSTER_CASE == 8
int main(void)
{
    int result = 1;
    switch (0x41)
    {
    case u8'A': result = 0; break;
    }
    return result;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int result = 1;
    switch (0x7f)
    {
    case u8'\177': result = u8'\x7f' == 0x7f ? 0 : 1; break;
    }
    return result;
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned char letter = u8'R';
    const int value = u8'\x52';
    return letter != 0x52 || value != 82;
}
#elif BUSTER_CASE == 11
static const unsigned char first = u8'A';
static const unsigned char second = u8'\x42';
static const unsigned char third = u8'\103';
int main(void)
{
    return first != 0x41 || second != 0x42 || third != 0x43;
}
#elif BUSTER_CASE == 12
int main(void)
{
    const unsigned char values[] = { u8'A', u8'\x42', u8'\103' };
    return sizeof values != 3u || values[0] != 0x41 || values[1] != 0x42 || values[2] != 0x43;
}
#elif BUSTER_CASE == 13
int main(void)
{
    const int sum = u8'A' + 1 == 0x42 && u8'A' - 1 == 0x40 && u8'A' * 2 == 130;
    return !(sum && u8'\x7f' + u8'\x01' == 128 && sizeof(u8'A' + u8'\x01') == sizeof(int));
}
#elif BUSTER_CASE == 14
int main(void)
{
    const int unary = -u8'A' == -65 && ~u8'\0' == -1 && (u8'\x01' << 7) == 128;
    const int compare = u8'A' < u8'B' && u8'z' > u8'a' && u8'\x7f' >= u8'\177';
    return !(unary && compare && (u8'\x7f' >> 1) == 0x3f);
}
#elif BUSTER_CASE == 15
int main(void)
{
    const int type = _Generic(u8'\x7f', unsigned char: 1, default: 0);
    const int promoted = _Generic(u8'\177' + 0, int: 1, default: 0);
    return !(type && promoted && sizeof(u8'\x41') == 1u);
}
#elif BUSTER_CASE == 16
enum
{
    BUSTER_U8_VALUE = u8'A',
};
int main(void)
{
    const int ok = BUSTER_U8_VALUE == 0x41 && _Generic(u8'\101', unsigned char: 1, default: 0);
    return !ok;
}
#else
#error BUSTER_CASE must be between 1 and 16
#endif
