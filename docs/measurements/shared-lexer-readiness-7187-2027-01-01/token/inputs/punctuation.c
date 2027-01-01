#define AND &&
#define GE >=
int g(unsigned x, unsigned y)
{
    x <<= 1;
    y >>= 1;
    x |= y;
    x ^= y;
    x &= 127;
    return x GE y AND (x != 1 || y <= 9);
}
