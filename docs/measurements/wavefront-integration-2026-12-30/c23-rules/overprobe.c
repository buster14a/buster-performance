static int extents;
static int extent(void) { ++extents; return 3; }
static int values[3] = { 17, 23, 42 };
static int t_aligned(int n, ...)
{
    _Alignas(64) auto p = (int (*)[extent()])values;
    _Alignas(64) __auto_type q = (int (*)[extent()])values;
    if (((unsigned long)&p | (unsigned long)&q) & 63) { return 4; }
    if (p != (void *)values || q != p || &p == &q) { return 8; }
    if (sizeof *p != 12 || sizeof *q != 12 || extents != n) { return 16; }
    return (*p)[2] != 42 || (*q)[1] != 23;
}
int get(void) { return t_aligned(2, 5); }
