void f(char x, short y, unsigned char *p)
{
    x <<= 8;
    y >>= 16;
    *p <<= 8;
    (void)x;
    (void)y;
}
