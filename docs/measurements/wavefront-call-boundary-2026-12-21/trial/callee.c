#include "boundary.h"

int byte_arg(unsigned char x)
{
    return x;
}

int half_arg(unsigned short x)
{
    return x;
}

int across(int a, unsigned char b, int c, unsigned short d)
{
    return a + 2 * b + c + d;
}

int seventh(int a, int b, int c, int d, int e, int f, unsigned char g)
{
    return a + b + c + d + e + f + g;
}

unsigned char byte_result(unsigned x)
{
    return x * 7u + 19u;
}

unsigned short half_result(unsigned x)
{
    return (x ^ 0x2222u) + 0x10000u;
}

unsigned char branch_result(int pick, int a, int b)
{
    return pick ? a : b;
}

unsigned short negative_result(int a, int b)
{
    return a - b;
}

int score(float x)
{
    return x == 1.75f ? 31 : 9;
}

int mixed(double x, float y, int z)
{
    return x == 9.0 && y == -2.5f && z == 7 ? 41 : 13;
}

int by_callback(int tag, float x)
{
    return tag == 63 && x == 0.125f ? 47 : 12;
}

int choose(unsigned char x, float y)
{
    return x == 53 && y == 4.5f ? 19 : 6;
}
