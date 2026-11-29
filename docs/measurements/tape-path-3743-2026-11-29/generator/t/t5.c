// t5.c (written by a script): every conversion between the integer types: of an object, of a computed value, of a
// call's result, of an assignment's and an increment's value, and through a comparison and arithmetic at the
// converted width; compared with clang's.
#include <stdio.h>
static volatile char v_c;
static volatile signed char v_sc;
static volatile unsigned char v_uc;
static volatile short v_s;
static volatile unsigned short v_us;
static volatile int v_i;
static volatile unsigned v_u;
static volatile long v_l;
static volatile unsigned long v_ul;
static char ret_c(void) { return v_c; }
static signed char ret_sc(void) { return v_sc; }
static unsigned char ret_uc(void) { return v_uc; }
static short ret_s(void) { return v_s; }
static unsigned short ret_us(void) { return v_us; }
static int ret_i(void) { return v_i; }
static unsigned ret_u(void) { return v_u; }
static long ret_l(void) { return v_l; }
static unsigned long ret_ul(void) { return v_ul; }
static char pass_c(char x) { return x; }
static signed char pass_sc(signed char x) { return x; }
static unsigned char pass_uc(unsigned char x) { return x; }
static short pass_s(short x) { return x; }
static unsigned short pass_us(unsigned short x) { return x; }
static int pass_i(int x) { return x; }
static unsigned pass_u(unsigned x) { return x; }
static long pass_l(long x) { return x; }
static unsigned long pass_ul(unsigned long x) { return x; }
static unsigned long h;
static void mix(unsigned long v) { h = (h ^ v) * 0x100000001b3ul + (h >> 29); }
static void from_c(void)
{
    mix((unsigned long)(char)v_c);
    mix((unsigned long)(char)(v_c + 1));
    mix((unsigned long)(1 >= (char)v_c));
    mix((unsigned long)((char)v_c * 3 + (char)(v_c >> 1)));
    { char x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { char x = (char)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_c | 1))); }
    mix((unsigned long)(char)(char)(v_c + 1));
    mix((unsigned long)(char)ret_c());
    mix((unsigned long)(char)pass_c((char)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_c()));
    { char y; mix((unsigned long)(char)(y = v_c)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { char y = v_c; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_c);
    mix((unsigned long)(signed char)(v_c + 1));
    mix((unsigned long)(1 >= (signed char)v_c));
    mix((unsigned long)((signed char)v_c * 3 + (signed char)(v_c >> 1)));
    { signed char x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_c | 1))); }
    mix((unsigned long)(signed char)(char)(v_c + 1));
    mix((unsigned long)(signed char)ret_c());
    mix((unsigned long)(signed char)pass_c((char)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_c()));
    { char y; mix((unsigned long)(signed char)(y = v_c)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { char y = v_c; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_c);
    mix((unsigned long)(unsigned char)(v_c + 1));
    mix((unsigned long)(1 >= (unsigned char)v_c));
    mix((unsigned long)((unsigned char)v_c * 3 + (unsigned char)(v_c >> 1)));
    { unsigned char x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_c | 1))); }
    mix((unsigned long)(unsigned char)(char)(v_c + 1));
    mix((unsigned long)(unsigned char)ret_c());
    mix((unsigned long)(unsigned char)pass_c((char)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_c()));
    { char y; mix((unsigned long)(unsigned char)(y = v_c)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { char y = v_c; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_c);
    mix((unsigned long)(short)(v_c + 1));
    mix((unsigned long)(1 >= (short)v_c));
    mix((unsigned long)((short)v_c * 3 + (short)(v_c >> 1)));
    { short x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { short x = (short)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_c | 1))); }
    mix((unsigned long)(short)(char)(v_c + 1));
    mix((unsigned long)(short)ret_c());
    mix((unsigned long)(short)pass_c((char)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_c()));
    { char y; mix((unsigned long)(short)(y = v_c)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { char y = v_c; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_c);
    mix((unsigned long)(unsigned short)(v_c + 1));
    mix((unsigned long)(1 >= (unsigned short)v_c));
    mix((unsigned long)((unsigned short)v_c * 3 + (unsigned short)(v_c >> 1)));
    { unsigned short x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_c | 1))); }
    mix((unsigned long)(unsigned short)(char)(v_c + 1));
    mix((unsigned long)(unsigned short)ret_c());
    mix((unsigned long)(unsigned short)pass_c((char)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_c()));
    { char y; mix((unsigned long)(unsigned short)(y = v_c)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { char y = v_c; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_c);
    mix((unsigned long)(int)(v_c + 1));
    mix((unsigned long)(1 >= (int)v_c));
    mix((unsigned long)((int)v_c * 3 + (int)(v_c >> 1)));
    { int x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { int x = (int)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_c | 1))); }
    mix((unsigned long)(int)(char)(v_c + 1));
    mix((unsigned long)(int)ret_c());
    mix((unsigned long)(int)pass_c((char)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_c()));
    { char y; mix((unsigned long)(int)(y = v_c)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { char y = v_c; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_c);
    mix((unsigned long)(unsigned)(v_c + 1));
    mix((unsigned long)(1 >= (unsigned)v_c));
    mix((unsigned long)((unsigned)v_c * 3 + (unsigned)(v_c >> 1)));
    { unsigned x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_c | 1))); }
    mix((unsigned long)(unsigned)(char)(v_c + 1));
    mix((unsigned long)(unsigned)ret_c());
    mix((unsigned long)(unsigned)pass_c((char)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_c()));
    { char y; mix((unsigned long)(unsigned)(y = v_c)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { char y = v_c; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_c);
    mix((unsigned long)(long)(v_c + 1));
    mix((unsigned long)(1 >= (long)v_c));
    mix((unsigned long)((long)v_c * 3 + (long)(v_c >> 1)));
    { long x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { long x = (long)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_c | 1))); }
    mix((unsigned long)(long)(char)(v_c + 1));
    mix((unsigned long)(long)ret_c());
    mix((unsigned long)(long)pass_c((char)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_c()));
    { char y; mix((unsigned long)(long)(y = v_c)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { char y = v_c; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_c);
    mix((unsigned long)(unsigned long)(v_c + 1));
    mix((unsigned long)(1 >= (unsigned long)v_c));
    mix((unsigned long)((unsigned long)v_c * 3 + (unsigned long)(v_c >> 1)));
    { unsigned long x = v_c; x += v_c; mix((unsigned long)x); mix((unsigned long)(x < v_c)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_c; char y = (char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_c | 1))); }
    mix((unsigned long)(unsigned long)(char)(v_c + 1));
    mix((unsigned long)(unsigned long)ret_c());
    mix((unsigned long)(unsigned long)pass_c((char)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_c()));
    { char y; mix((unsigned long)(unsigned long)(y = v_c)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { char y = v_c; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_sc(void)
{
    mix((unsigned long)(char)v_sc);
    mix((unsigned long)(char)(v_sc + 1));
    mix((unsigned long)(1 >= (char)v_sc));
    mix((unsigned long)((char)v_sc * 3 + (char)(v_sc >> 1)));
    { char x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { char x = (char)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_sc | 1))); }
    mix((unsigned long)(char)(signed char)(v_sc + 1));
    mix((unsigned long)(char)ret_sc());
    mix((unsigned long)(char)pass_sc((signed char)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_sc()));
    { signed char y; mix((unsigned long)(char)(y = v_sc)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { signed char y = v_sc; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_sc);
    mix((unsigned long)(signed char)(v_sc + 1));
    mix((unsigned long)(1 >= (signed char)v_sc));
    mix((unsigned long)((signed char)v_sc * 3 + (signed char)(v_sc >> 1)));
    { signed char x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_sc | 1))); }
    mix((unsigned long)(signed char)(signed char)(v_sc + 1));
    mix((unsigned long)(signed char)ret_sc());
    mix((unsigned long)(signed char)pass_sc((signed char)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_sc()));
    { signed char y; mix((unsigned long)(signed char)(y = v_sc)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { signed char y = v_sc; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_sc);
    mix((unsigned long)(unsigned char)(v_sc + 1));
    mix((unsigned long)(1 >= (unsigned char)v_sc));
    mix((unsigned long)((unsigned char)v_sc * 3 + (unsigned char)(v_sc >> 1)));
    { unsigned char x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_sc | 1))); }
    mix((unsigned long)(unsigned char)(signed char)(v_sc + 1));
    mix((unsigned long)(unsigned char)ret_sc());
    mix((unsigned long)(unsigned char)pass_sc((signed char)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_sc()));
    { signed char y; mix((unsigned long)(unsigned char)(y = v_sc)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { signed char y = v_sc; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_sc);
    mix((unsigned long)(short)(v_sc + 1));
    mix((unsigned long)(1 >= (short)v_sc));
    mix((unsigned long)((short)v_sc * 3 + (short)(v_sc >> 1)));
    { short x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { short x = (short)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_sc | 1))); }
    mix((unsigned long)(short)(signed char)(v_sc + 1));
    mix((unsigned long)(short)ret_sc());
    mix((unsigned long)(short)pass_sc((signed char)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_sc()));
    { signed char y; mix((unsigned long)(short)(y = v_sc)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { signed char y = v_sc; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_sc);
    mix((unsigned long)(unsigned short)(v_sc + 1));
    mix((unsigned long)(1 >= (unsigned short)v_sc));
    mix((unsigned long)((unsigned short)v_sc * 3 + (unsigned short)(v_sc >> 1)));
    { unsigned short x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_sc | 1))); }
    mix((unsigned long)(unsigned short)(signed char)(v_sc + 1));
    mix((unsigned long)(unsigned short)ret_sc());
    mix((unsigned long)(unsigned short)pass_sc((signed char)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_sc()));
    { signed char y; mix((unsigned long)(unsigned short)(y = v_sc)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { signed char y = v_sc; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_sc);
    mix((unsigned long)(int)(v_sc + 1));
    mix((unsigned long)(1 >= (int)v_sc));
    mix((unsigned long)((int)v_sc * 3 + (int)(v_sc >> 1)));
    { int x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { int x = (int)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_sc | 1))); }
    mix((unsigned long)(int)(signed char)(v_sc + 1));
    mix((unsigned long)(int)ret_sc());
    mix((unsigned long)(int)pass_sc((signed char)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_sc()));
    { signed char y; mix((unsigned long)(int)(y = v_sc)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { signed char y = v_sc; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_sc);
    mix((unsigned long)(unsigned)(v_sc + 1));
    mix((unsigned long)(1 >= (unsigned)v_sc));
    mix((unsigned long)((unsigned)v_sc * 3 + (unsigned)(v_sc >> 1)));
    { unsigned x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_sc | 1))); }
    mix((unsigned long)(unsigned)(signed char)(v_sc + 1));
    mix((unsigned long)(unsigned)ret_sc());
    mix((unsigned long)(unsigned)pass_sc((signed char)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_sc()));
    { signed char y; mix((unsigned long)(unsigned)(y = v_sc)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { signed char y = v_sc; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_sc);
    mix((unsigned long)(long)(v_sc + 1));
    mix((unsigned long)(1 >= (long)v_sc));
    mix((unsigned long)((long)v_sc * 3 + (long)(v_sc >> 1)));
    { long x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { long x = (long)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_sc | 1))); }
    mix((unsigned long)(long)(signed char)(v_sc + 1));
    mix((unsigned long)(long)ret_sc());
    mix((unsigned long)(long)pass_sc((signed char)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_sc()));
    { signed char y; mix((unsigned long)(long)(y = v_sc)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { signed char y = v_sc; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_sc);
    mix((unsigned long)(unsigned long)(v_sc + 1));
    mix((unsigned long)(1 >= (unsigned long)v_sc));
    mix((unsigned long)((unsigned long)v_sc * 3 + (unsigned long)(v_sc >> 1)));
    { unsigned long x = v_sc; x += v_sc; mix((unsigned long)x); mix((unsigned long)(x < v_sc)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_sc; signed char y = (signed char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_sc | 1))); }
    mix((unsigned long)(unsigned long)(signed char)(v_sc + 1));
    mix((unsigned long)(unsigned long)ret_sc());
    mix((unsigned long)(unsigned long)pass_sc((signed char)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_sc()));
    { signed char y; mix((unsigned long)(unsigned long)(y = v_sc)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { signed char y = v_sc; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_uc(void)
{
    mix((unsigned long)(char)v_uc);
    mix((unsigned long)(char)(v_uc + 1));
    mix((unsigned long)(1 >= (char)v_uc));
    mix((unsigned long)((char)v_uc * 3 + (char)(v_uc >> 1)));
    { char x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { char x = (char)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_uc | 1))); }
    mix((unsigned long)(char)(unsigned char)(v_uc + 1));
    mix((unsigned long)(char)ret_uc());
    mix((unsigned long)(char)pass_uc((unsigned char)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_uc()));
    { unsigned char y; mix((unsigned long)(char)(y = v_uc)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { unsigned char y = v_uc; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_uc);
    mix((unsigned long)(signed char)(v_uc + 1));
    mix((unsigned long)(1 >= (signed char)v_uc));
    mix((unsigned long)((signed char)v_uc * 3 + (signed char)(v_uc >> 1)));
    { signed char x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_uc | 1))); }
    mix((unsigned long)(signed char)(unsigned char)(v_uc + 1));
    mix((unsigned long)(signed char)ret_uc());
    mix((unsigned long)(signed char)pass_uc((unsigned char)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_uc()));
    { unsigned char y; mix((unsigned long)(signed char)(y = v_uc)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { unsigned char y = v_uc; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_uc);
    mix((unsigned long)(unsigned char)(v_uc + 1));
    mix((unsigned long)(1 >= (unsigned char)v_uc));
    mix((unsigned long)((unsigned char)v_uc * 3 + (unsigned char)(v_uc >> 1)));
    { unsigned char x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_uc | 1))); }
    mix((unsigned long)(unsigned char)(unsigned char)(v_uc + 1));
    mix((unsigned long)(unsigned char)ret_uc());
    mix((unsigned long)(unsigned char)pass_uc((unsigned char)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_uc()));
    { unsigned char y; mix((unsigned long)(unsigned char)(y = v_uc)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { unsigned char y = v_uc; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_uc);
    mix((unsigned long)(short)(v_uc + 1));
    mix((unsigned long)(1 >= (short)v_uc));
    mix((unsigned long)((short)v_uc * 3 + (short)(v_uc >> 1)));
    { short x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { short x = (short)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_uc | 1))); }
    mix((unsigned long)(short)(unsigned char)(v_uc + 1));
    mix((unsigned long)(short)ret_uc());
    mix((unsigned long)(short)pass_uc((unsigned char)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_uc()));
    { unsigned char y; mix((unsigned long)(short)(y = v_uc)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { unsigned char y = v_uc; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_uc);
    mix((unsigned long)(unsigned short)(v_uc + 1));
    mix((unsigned long)(1 >= (unsigned short)v_uc));
    mix((unsigned long)((unsigned short)v_uc * 3 + (unsigned short)(v_uc >> 1)));
    { unsigned short x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_uc | 1))); }
    mix((unsigned long)(unsigned short)(unsigned char)(v_uc + 1));
    mix((unsigned long)(unsigned short)ret_uc());
    mix((unsigned long)(unsigned short)pass_uc((unsigned char)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_uc()));
    { unsigned char y; mix((unsigned long)(unsigned short)(y = v_uc)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { unsigned char y = v_uc; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_uc);
    mix((unsigned long)(int)(v_uc + 1));
    mix((unsigned long)(1 >= (int)v_uc));
    mix((unsigned long)((int)v_uc * 3 + (int)(v_uc >> 1)));
    { int x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { int x = (int)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_uc | 1))); }
    mix((unsigned long)(int)(unsigned char)(v_uc + 1));
    mix((unsigned long)(int)ret_uc());
    mix((unsigned long)(int)pass_uc((unsigned char)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_uc()));
    { unsigned char y; mix((unsigned long)(int)(y = v_uc)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { unsigned char y = v_uc; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_uc);
    mix((unsigned long)(unsigned)(v_uc + 1));
    mix((unsigned long)(1 >= (unsigned)v_uc));
    mix((unsigned long)((unsigned)v_uc * 3 + (unsigned)(v_uc >> 1)));
    { unsigned x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_uc | 1))); }
    mix((unsigned long)(unsigned)(unsigned char)(v_uc + 1));
    mix((unsigned long)(unsigned)ret_uc());
    mix((unsigned long)(unsigned)pass_uc((unsigned char)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_uc()));
    { unsigned char y; mix((unsigned long)(unsigned)(y = v_uc)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { unsigned char y = v_uc; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_uc);
    mix((unsigned long)(long)(v_uc + 1));
    mix((unsigned long)(1 >= (long)v_uc));
    mix((unsigned long)((long)v_uc * 3 + (long)(v_uc >> 1)));
    { long x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { long x = (long)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_uc | 1))); }
    mix((unsigned long)(long)(unsigned char)(v_uc + 1));
    mix((unsigned long)(long)ret_uc());
    mix((unsigned long)(long)pass_uc((unsigned char)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_uc()));
    { unsigned char y; mix((unsigned long)(long)(y = v_uc)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { unsigned char y = v_uc; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_uc);
    mix((unsigned long)(unsigned long)(v_uc + 1));
    mix((unsigned long)(1 >= (unsigned long)v_uc));
    mix((unsigned long)((unsigned long)v_uc * 3 + (unsigned long)(v_uc >> 1)));
    { unsigned long x = v_uc; x += v_uc; mix((unsigned long)x); mix((unsigned long)(x < v_uc)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_uc; unsigned char y = (unsigned char)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_uc | 1))); }
    mix((unsigned long)(unsigned long)(unsigned char)(v_uc + 1));
    mix((unsigned long)(unsigned long)ret_uc());
    mix((unsigned long)(unsigned long)pass_uc((unsigned char)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_uc()));
    { unsigned char y; mix((unsigned long)(unsigned long)(y = v_uc)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { unsigned char y = v_uc; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_s(void)
{
    mix((unsigned long)(char)v_s);
    mix((unsigned long)(char)(v_s + 1));
    mix((unsigned long)(1 >= (char)v_s));
    mix((unsigned long)((char)v_s * 3 + (char)(v_s >> 1)));
    { char x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { char x = (char)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_s | 1))); }
    mix((unsigned long)(char)(short)(v_s + 1));
    mix((unsigned long)(char)ret_s());
    mix((unsigned long)(char)pass_s((short)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_s()));
    { short y; mix((unsigned long)(char)(y = v_s)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { short y = v_s; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_s);
    mix((unsigned long)(signed char)(v_s + 1));
    mix((unsigned long)(1 >= (signed char)v_s));
    mix((unsigned long)((signed char)v_s * 3 + (signed char)(v_s >> 1)));
    { signed char x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_s | 1))); }
    mix((unsigned long)(signed char)(short)(v_s + 1));
    mix((unsigned long)(signed char)ret_s());
    mix((unsigned long)(signed char)pass_s((short)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_s()));
    { short y; mix((unsigned long)(signed char)(y = v_s)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { short y = v_s; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_s);
    mix((unsigned long)(unsigned char)(v_s + 1));
    mix((unsigned long)(1 >= (unsigned char)v_s));
    mix((unsigned long)((unsigned char)v_s * 3 + (unsigned char)(v_s >> 1)));
    { unsigned char x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_s | 1))); }
    mix((unsigned long)(unsigned char)(short)(v_s + 1));
    mix((unsigned long)(unsigned char)ret_s());
    mix((unsigned long)(unsigned char)pass_s((short)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_s()));
    { short y; mix((unsigned long)(unsigned char)(y = v_s)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { short y = v_s; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_s);
    mix((unsigned long)(short)(v_s + 1));
    mix((unsigned long)(1 >= (short)v_s));
    mix((unsigned long)((short)v_s * 3 + (short)(v_s >> 1)));
    { short x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { short x = (short)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_s | 1))); }
    mix((unsigned long)(short)(short)(v_s + 1));
    mix((unsigned long)(short)ret_s());
    mix((unsigned long)(short)pass_s((short)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_s()));
    { short y; mix((unsigned long)(short)(y = v_s)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { short y = v_s; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_s);
    mix((unsigned long)(unsigned short)(v_s + 1));
    mix((unsigned long)(1 >= (unsigned short)v_s));
    mix((unsigned long)((unsigned short)v_s * 3 + (unsigned short)(v_s >> 1)));
    { unsigned short x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_s | 1))); }
    mix((unsigned long)(unsigned short)(short)(v_s + 1));
    mix((unsigned long)(unsigned short)ret_s());
    mix((unsigned long)(unsigned short)pass_s((short)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_s()));
    { short y; mix((unsigned long)(unsigned short)(y = v_s)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { short y = v_s; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_s);
    mix((unsigned long)(int)(v_s + 1));
    mix((unsigned long)(1 >= (int)v_s));
    mix((unsigned long)((int)v_s * 3 + (int)(v_s >> 1)));
    { int x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { int x = (int)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_s | 1))); }
    mix((unsigned long)(int)(short)(v_s + 1));
    mix((unsigned long)(int)ret_s());
    mix((unsigned long)(int)pass_s((short)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_s()));
    { short y; mix((unsigned long)(int)(y = v_s)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { short y = v_s; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_s);
    mix((unsigned long)(unsigned)(v_s + 1));
    mix((unsigned long)(1 >= (unsigned)v_s));
    mix((unsigned long)((unsigned)v_s * 3 + (unsigned)(v_s >> 1)));
    { unsigned x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_s | 1))); }
    mix((unsigned long)(unsigned)(short)(v_s + 1));
    mix((unsigned long)(unsigned)ret_s());
    mix((unsigned long)(unsigned)pass_s((short)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_s()));
    { short y; mix((unsigned long)(unsigned)(y = v_s)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { short y = v_s; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_s);
    mix((unsigned long)(long)(v_s + 1));
    mix((unsigned long)(1 >= (long)v_s));
    mix((unsigned long)((long)v_s * 3 + (long)(v_s >> 1)));
    { long x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { long x = (long)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_s | 1))); }
    mix((unsigned long)(long)(short)(v_s + 1));
    mix((unsigned long)(long)ret_s());
    mix((unsigned long)(long)pass_s((short)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_s()));
    { short y; mix((unsigned long)(long)(y = v_s)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { short y = v_s; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_s);
    mix((unsigned long)(unsigned long)(v_s + 1));
    mix((unsigned long)(1 >= (unsigned long)v_s));
    mix((unsigned long)((unsigned long)v_s * 3 + (unsigned long)(v_s >> 1)));
    { unsigned long x = v_s; x += v_s; mix((unsigned long)x); mix((unsigned long)(x < v_s)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_s; short y = (short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_s | 1))); }
    mix((unsigned long)(unsigned long)(short)(v_s + 1));
    mix((unsigned long)(unsigned long)ret_s());
    mix((unsigned long)(unsigned long)pass_s((short)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_s()));
    { short y; mix((unsigned long)(unsigned long)(y = v_s)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { short y = v_s; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_us(void)
{
    mix((unsigned long)(char)v_us);
    mix((unsigned long)(char)(v_us + 1));
    mix((unsigned long)(1 >= (char)v_us));
    mix((unsigned long)((char)v_us * 3 + (char)(v_us >> 1)));
    { char x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { char x = (char)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_us | 1))); }
    mix((unsigned long)(char)(unsigned short)(v_us + 1));
    mix((unsigned long)(char)ret_us());
    mix((unsigned long)(char)pass_us((unsigned short)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_us()));
    { unsigned short y; mix((unsigned long)(char)(y = v_us)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { unsigned short y = v_us; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_us);
    mix((unsigned long)(signed char)(v_us + 1));
    mix((unsigned long)(1 >= (signed char)v_us));
    mix((unsigned long)((signed char)v_us * 3 + (signed char)(v_us >> 1)));
    { signed char x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_us | 1))); }
    mix((unsigned long)(signed char)(unsigned short)(v_us + 1));
    mix((unsigned long)(signed char)ret_us());
    mix((unsigned long)(signed char)pass_us((unsigned short)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_us()));
    { unsigned short y; mix((unsigned long)(signed char)(y = v_us)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { unsigned short y = v_us; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_us);
    mix((unsigned long)(unsigned char)(v_us + 1));
    mix((unsigned long)(1 >= (unsigned char)v_us));
    mix((unsigned long)((unsigned char)v_us * 3 + (unsigned char)(v_us >> 1)));
    { unsigned char x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_us | 1))); }
    mix((unsigned long)(unsigned char)(unsigned short)(v_us + 1));
    mix((unsigned long)(unsigned char)ret_us());
    mix((unsigned long)(unsigned char)pass_us((unsigned short)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_us()));
    { unsigned short y; mix((unsigned long)(unsigned char)(y = v_us)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { unsigned short y = v_us; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_us);
    mix((unsigned long)(short)(v_us + 1));
    mix((unsigned long)(1 >= (short)v_us));
    mix((unsigned long)((short)v_us * 3 + (short)(v_us >> 1)));
    { short x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { short x = (short)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_us | 1))); }
    mix((unsigned long)(short)(unsigned short)(v_us + 1));
    mix((unsigned long)(short)ret_us());
    mix((unsigned long)(short)pass_us((unsigned short)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_us()));
    { unsigned short y; mix((unsigned long)(short)(y = v_us)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { unsigned short y = v_us; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_us);
    mix((unsigned long)(unsigned short)(v_us + 1));
    mix((unsigned long)(1 >= (unsigned short)v_us));
    mix((unsigned long)((unsigned short)v_us * 3 + (unsigned short)(v_us >> 1)));
    { unsigned short x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_us | 1))); }
    mix((unsigned long)(unsigned short)(unsigned short)(v_us + 1));
    mix((unsigned long)(unsigned short)ret_us());
    mix((unsigned long)(unsigned short)pass_us((unsigned short)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_us()));
    { unsigned short y; mix((unsigned long)(unsigned short)(y = v_us)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { unsigned short y = v_us; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_us);
    mix((unsigned long)(int)(v_us + 1));
    mix((unsigned long)(1 >= (int)v_us));
    mix((unsigned long)((int)v_us * 3 + (int)(v_us >> 1)));
    { int x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { int x = (int)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_us | 1))); }
    mix((unsigned long)(int)(unsigned short)(v_us + 1));
    mix((unsigned long)(int)ret_us());
    mix((unsigned long)(int)pass_us((unsigned short)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_us()));
    { unsigned short y; mix((unsigned long)(int)(y = v_us)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { unsigned short y = v_us; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_us);
    mix((unsigned long)(unsigned)(v_us + 1));
    mix((unsigned long)(1 >= (unsigned)v_us));
    mix((unsigned long)((unsigned)v_us * 3 + (unsigned)(v_us >> 1)));
    { unsigned x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_us | 1))); }
    mix((unsigned long)(unsigned)(unsigned short)(v_us + 1));
    mix((unsigned long)(unsigned)ret_us());
    mix((unsigned long)(unsigned)pass_us((unsigned short)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_us()));
    { unsigned short y; mix((unsigned long)(unsigned)(y = v_us)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { unsigned short y = v_us; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_us);
    mix((unsigned long)(long)(v_us + 1));
    mix((unsigned long)(1 >= (long)v_us));
    mix((unsigned long)((long)v_us * 3 + (long)(v_us >> 1)));
    { long x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { long x = (long)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_us | 1))); }
    mix((unsigned long)(long)(unsigned short)(v_us + 1));
    mix((unsigned long)(long)ret_us());
    mix((unsigned long)(long)pass_us((unsigned short)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_us()));
    { unsigned short y; mix((unsigned long)(long)(y = v_us)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { unsigned short y = v_us; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_us);
    mix((unsigned long)(unsigned long)(v_us + 1));
    mix((unsigned long)(1 >= (unsigned long)v_us));
    mix((unsigned long)((unsigned long)v_us * 3 + (unsigned long)(v_us >> 1)));
    { unsigned long x = v_us; x += v_us; mix((unsigned long)x); mix((unsigned long)(x < v_us)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_us; unsigned short y = (unsigned short)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_us | 1))); }
    mix((unsigned long)(unsigned long)(unsigned short)(v_us + 1));
    mix((unsigned long)(unsigned long)ret_us());
    mix((unsigned long)(unsigned long)pass_us((unsigned short)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_us()));
    { unsigned short y; mix((unsigned long)(unsigned long)(y = v_us)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { unsigned short y = v_us; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_i(void)
{
    mix((unsigned long)(char)v_i);
    mix((unsigned long)(char)(v_i + 1));
    mix((unsigned long)(1 >= (char)v_i));
    mix((unsigned long)((char)v_i * 3 + (char)(v_i >> 1)));
    { char x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { char x = (char)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_i | 1))); }
    mix((unsigned long)(char)(int)(v_i + 1));
    mix((unsigned long)(char)ret_i());
    mix((unsigned long)(char)pass_i((int)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_i()));
    { int y; mix((unsigned long)(char)(y = v_i)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { int y = v_i; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_i);
    mix((unsigned long)(signed char)(v_i + 1));
    mix((unsigned long)(1 >= (signed char)v_i));
    mix((unsigned long)((signed char)v_i * 3 + (signed char)(v_i >> 1)));
    { signed char x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_i | 1))); }
    mix((unsigned long)(signed char)(int)(v_i + 1));
    mix((unsigned long)(signed char)ret_i());
    mix((unsigned long)(signed char)pass_i((int)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_i()));
    { int y; mix((unsigned long)(signed char)(y = v_i)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { int y = v_i; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_i);
    mix((unsigned long)(unsigned char)(v_i + 1));
    mix((unsigned long)(1 >= (unsigned char)v_i));
    mix((unsigned long)((unsigned char)v_i * 3 + (unsigned char)(v_i >> 1)));
    { unsigned char x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_i | 1))); }
    mix((unsigned long)(unsigned char)(int)(v_i + 1));
    mix((unsigned long)(unsigned char)ret_i());
    mix((unsigned long)(unsigned char)pass_i((int)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_i()));
    { int y; mix((unsigned long)(unsigned char)(y = v_i)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { int y = v_i; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_i);
    mix((unsigned long)(short)(v_i + 1));
    mix((unsigned long)(1 >= (short)v_i));
    mix((unsigned long)((short)v_i * 3 + (short)(v_i >> 1)));
    { short x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { short x = (short)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_i | 1))); }
    mix((unsigned long)(short)(int)(v_i + 1));
    mix((unsigned long)(short)ret_i());
    mix((unsigned long)(short)pass_i((int)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_i()));
    { int y; mix((unsigned long)(short)(y = v_i)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { int y = v_i; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_i);
    mix((unsigned long)(unsigned short)(v_i + 1));
    mix((unsigned long)(1 >= (unsigned short)v_i));
    mix((unsigned long)((unsigned short)v_i * 3 + (unsigned short)(v_i >> 1)));
    { unsigned short x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_i | 1))); }
    mix((unsigned long)(unsigned short)(int)(v_i + 1));
    mix((unsigned long)(unsigned short)ret_i());
    mix((unsigned long)(unsigned short)pass_i((int)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_i()));
    { int y; mix((unsigned long)(unsigned short)(y = v_i)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { int y = v_i; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_i);
    mix((unsigned long)(int)(v_i + 1));
    mix((unsigned long)(1 >= (int)v_i));
    mix((unsigned long)((int)v_i * 3 + (int)(v_i >> 1)));
    { int x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { int x = (int)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_i | 1))); }
    mix((unsigned long)(int)(int)(v_i + 1));
    mix((unsigned long)(int)ret_i());
    mix((unsigned long)(int)pass_i((int)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_i()));
    { int y; mix((unsigned long)(int)(y = v_i)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { int y = v_i; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_i);
    mix((unsigned long)(unsigned)(v_i + 1));
    mix((unsigned long)(1 >= (unsigned)v_i));
    mix((unsigned long)((unsigned)v_i * 3 + (unsigned)(v_i >> 1)));
    { unsigned x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_i | 1))); }
    mix((unsigned long)(unsigned)(int)(v_i + 1));
    mix((unsigned long)(unsigned)ret_i());
    mix((unsigned long)(unsigned)pass_i((int)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_i()));
    { int y; mix((unsigned long)(unsigned)(y = v_i)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { int y = v_i; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_i);
    mix((unsigned long)(long)(v_i + 1));
    mix((unsigned long)(1 >= (long)v_i));
    mix((unsigned long)((long)v_i * 3 + (long)(v_i >> 1)));
    { long x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { long x = (long)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_i | 1))); }
    mix((unsigned long)(long)(int)(v_i + 1));
    mix((unsigned long)(long)ret_i());
    mix((unsigned long)(long)pass_i((int)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_i()));
    { int y; mix((unsigned long)(long)(y = v_i)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { int y = v_i; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_i);
    mix((unsigned long)(unsigned long)(v_i + 1));
    mix((unsigned long)(1 >= (unsigned long)v_i));
    mix((unsigned long)((unsigned long)v_i * 3 + (unsigned long)(v_i >> 1)));
    { unsigned long x = v_i; x += v_i; mix((unsigned long)x); mix((unsigned long)(x < v_i)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_i; int y = (int)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_i | 1))); }
    mix((unsigned long)(unsigned long)(int)(v_i + 1));
    mix((unsigned long)(unsigned long)ret_i());
    mix((unsigned long)(unsigned long)pass_i((int)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_i()));
    { int y; mix((unsigned long)(unsigned long)(y = v_i)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { int y = v_i; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_u(void)
{
    mix((unsigned long)(char)v_u);
    mix((unsigned long)(char)(v_u + 1));
    mix((unsigned long)(1 >= (char)v_u));
    mix((unsigned long)((char)v_u * 3 + (char)(v_u >> 1)));
    { char x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { char x = (char)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_u | 1))); }
    mix((unsigned long)(char)(unsigned)(v_u + 1));
    mix((unsigned long)(char)ret_u());
    mix((unsigned long)(char)pass_u((unsigned)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_u()));
    { unsigned y; mix((unsigned long)(char)(y = v_u)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { unsigned y = v_u; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_u);
    mix((unsigned long)(signed char)(v_u + 1));
    mix((unsigned long)(1 >= (signed char)v_u));
    mix((unsigned long)((signed char)v_u * 3 + (signed char)(v_u >> 1)));
    { signed char x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_u | 1))); }
    mix((unsigned long)(signed char)(unsigned)(v_u + 1));
    mix((unsigned long)(signed char)ret_u());
    mix((unsigned long)(signed char)pass_u((unsigned)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_u()));
    { unsigned y; mix((unsigned long)(signed char)(y = v_u)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { unsigned y = v_u; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_u);
    mix((unsigned long)(unsigned char)(v_u + 1));
    mix((unsigned long)(1 >= (unsigned char)v_u));
    mix((unsigned long)((unsigned char)v_u * 3 + (unsigned char)(v_u >> 1)));
    { unsigned char x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_u | 1))); }
    mix((unsigned long)(unsigned char)(unsigned)(v_u + 1));
    mix((unsigned long)(unsigned char)ret_u());
    mix((unsigned long)(unsigned char)pass_u((unsigned)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_u()));
    { unsigned y; mix((unsigned long)(unsigned char)(y = v_u)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { unsigned y = v_u; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_u);
    mix((unsigned long)(short)(v_u + 1));
    mix((unsigned long)(1 >= (short)v_u));
    mix((unsigned long)((short)v_u * 3 + (short)(v_u >> 1)));
    { short x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { short x = (short)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_u | 1))); }
    mix((unsigned long)(short)(unsigned)(v_u + 1));
    mix((unsigned long)(short)ret_u());
    mix((unsigned long)(short)pass_u((unsigned)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_u()));
    { unsigned y; mix((unsigned long)(short)(y = v_u)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { unsigned y = v_u; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_u);
    mix((unsigned long)(unsigned short)(v_u + 1));
    mix((unsigned long)(1 >= (unsigned short)v_u));
    mix((unsigned long)((unsigned short)v_u * 3 + (unsigned short)(v_u >> 1)));
    { unsigned short x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_u | 1))); }
    mix((unsigned long)(unsigned short)(unsigned)(v_u + 1));
    mix((unsigned long)(unsigned short)ret_u());
    mix((unsigned long)(unsigned short)pass_u((unsigned)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_u()));
    { unsigned y; mix((unsigned long)(unsigned short)(y = v_u)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { unsigned y = v_u; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_u);
    mix((unsigned long)(int)(v_u + 1));
    mix((unsigned long)(1 >= (int)v_u));
    mix((unsigned long)((int)v_u * 3 + (int)(v_u >> 1)));
    { int x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { int x = (int)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_u | 1))); }
    mix((unsigned long)(int)(unsigned)(v_u + 1));
    mix((unsigned long)(int)ret_u());
    mix((unsigned long)(int)pass_u((unsigned)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_u()));
    { unsigned y; mix((unsigned long)(int)(y = v_u)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { unsigned y = v_u; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_u);
    mix((unsigned long)(unsigned)(v_u + 1));
    mix((unsigned long)(1 >= (unsigned)v_u));
    mix((unsigned long)((unsigned)v_u * 3 + (unsigned)(v_u >> 1)));
    { unsigned x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_u | 1))); }
    mix((unsigned long)(unsigned)(unsigned)(v_u + 1));
    mix((unsigned long)(unsigned)ret_u());
    mix((unsigned long)(unsigned)pass_u((unsigned)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_u()));
    { unsigned y; mix((unsigned long)(unsigned)(y = v_u)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { unsigned y = v_u; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_u);
    mix((unsigned long)(long)(v_u + 1));
    mix((unsigned long)(1 >= (long)v_u));
    mix((unsigned long)((long)v_u * 3 + (long)(v_u >> 1)));
    { long x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { long x = (long)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_u | 1))); }
    mix((unsigned long)(long)(unsigned)(v_u + 1));
    mix((unsigned long)(long)ret_u());
    mix((unsigned long)(long)pass_u((unsigned)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_u()));
    { unsigned y; mix((unsigned long)(long)(y = v_u)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { unsigned y = v_u; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_u);
    mix((unsigned long)(unsigned long)(v_u + 1));
    mix((unsigned long)(1 >= (unsigned long)v_u));
    mix((unsigned long)((unsigned long)v_u * 3 + (unsigned long)(v_u >> 1)));
    { unsigned long x = v_u; x += v_u; mix((unsigned long)x); mix((unsigned long)(x < v_u)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_u; unsigned y = (unsigned)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_u | 1))); }
    mix((unsigned long)(unsigned long)(unsigned)(v_u + 1));
    mix((unsigned long)(unsigned long)ret_u());
    mix((unsigned long)(unsigned long)pass_u((unsigned)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_u()));
    { unsigned y; mix((unsigned long)(unsigned long)(y = v_u)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { unsigned y = v_u; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_l(void)
{
    mix((unsigned long)(char)v_l);
    mix((unsigned long)(char)(v_l + 1));
    mix((unsigned long)(1 >= (char)v_l));
    mix((unsigned long)((char)v_l * 3 + (char)(v_l >> 1)));
    { char x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { char x = (char)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_l | 1))); }
    mix((unsigned long)(char)(long)(v_l + 1));
    mix((unsigned long)(char)ret_l());
    mix((unsigned long)(char)pass_l((long)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_l()));
    { long y; mix((unsigned long)(char)(y = v_l)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { long y = v_l; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_l);
    mix((unsigned long)(signed char)(v_l + 1));
    mix((unsigned long)(1 >= (signed char)v_l));
    mix((unsigned long)((signed char)v_l * 3 + (signed char)(v_l >> 1)));
    { signed char x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_l | 1))); }
    mix((unsigned long)(signed char)(long)(v_l + 1));
    mix((unsigned long)(signed char)ret_l());
    mix((unsigned long)(signed char)pass_l((long)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_l()));
    { long y; mix((unsigned long)(signed char)(y = v_l)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { long y = v_l; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_l);
    mix((unsigned long)(unsigned char)(v_l + 1));
    mix((unsigned long)(1 >= (unsigned char)v_l));
    mix((unsigned long)((unsigned char)v_l * 3 + (unsigned char)(v_l >> 1)));
    { unsigned char x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_l | 1))); }
    mix((unsigned long)(unsigned char)(long)(v_l + 1));
    mix((unsigned long)(unsigned char)ret_l());
    mix((unsigned long)(unsigned char)pass_l((long)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_l()));
    { long y; mix((unsigned long)(unsigned char)(y = v_l)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { long y = v_l; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_l);
    mix((unsigned long)(short)(v_l + 1));
    mix((unsigned long)(1 >= (short)v_l));
    mix((unsigned long)((short)v_l * 3 + (short)(v_l >> 1)));
    { short x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { short x = (short)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_l | 1))); }
    mix((unsigned long)(short)(long)(v_l + 1));
    mix((unsigned long)(short)ret_l());
    mix((unsigned long)(short)pass_l((long)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_l()));
    { long y; mix((unsigned long)(short)(y = v_l)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { long y = v_l; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_l);
    mix((unsigned long)(unsigned short)(v_l + 1));
    mix((unsigned long)(1 >= (unsigned short)v_l));
    mix((unsigned long)((unsigned short)v_l * 3 + (unsigned short)(v_l >> 1)));
    { unsigned short x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_l | 1))); }
    mix((unsigned long)(unsigned short)(long)(v_l + 1));
    mix((unsigned long)(unsigned short)ret_l());
    mix((unsigned long)(unsigned short)pass_l((long)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_l()));
    { long y; mix((unsigned long)(unsigned short)(y = v_l)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { long y = v_l; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_l);
    mix((unsigned long)(int)(v_l + 1));
    mix((unsigned long)(1 >= (int)v_l));
    mix((unsigned long)((int)v_l * 3 + (int)(v_l >> 1)));
    { int x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { int x = (int)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_l | 1))); }
    mix((unsigned long)(int)(long)(v_l + 1));
    mix((unsigned long)(int)ret_l());
    mix((unsigned long)(int)pass_l((long)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_l()));
    { long y; mix((unsigned long)(int)(y = v_l)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { long y = v_l; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_l);
    mix((unsigned long)(unsigned)(v_l + 1));
    mix((unsigned long)(1 >= (unsigned)v_l));
    mix((unsigned long)((unsigned)v_l * 3 + (unsigned)(v_l >> 1)));
    { unsigned x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_l | 1))); }
    mix((unsigned long)(unsigned)(long)(v_l + 1));
    mix((unsigned long)(unsigned)ret_l());
    mix((unsigned long)(unsigned)pass_l((long)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_l()));
    { long y; mix((unsigned long)(unsigned)(y = v_l)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { long y = v_l; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_l);
    mix((unsigned long)(long)(v_l + 1));
    mix((unsigned long)(1 >= (long)v_l));
    mix((unsigned long)((long)v_l * 3 + (long)(v_l >> 1)));
    { long x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { long x = (long)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_l | 1))); }
    mix((unsigned long)(long)(long)(v_l + 1));
    mix((unsigned long)(long)ret_l());
    mix((unsigned long)(long)pass_l((long)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_l()));
    { long y; mix((unsigned long)(long)(y = v_l)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { long y = v_l; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_l);
    mix((unsigned long)(unsigned long)(v_l + 1));
    mix((unsigned long)(1 >= (unsigned long)v_l));
    mix((unsigned long)((unsigned long)v_l * 3 + (unsigned long)(v_l >> 1)));
    { unsigned long x = v_l; x += v_l; mix((unsigned long)x); mix((unsigned long)(x < v_l)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_l; long y = (long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_l | 1))); }
    mix((unsigned long)(unsigned long)(long)(v_l + 1));
    mix((unsigned long)(unsigned long)ret_l());
    mix((unsigned long)(unsigned long)pass_l((long)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_l()));
    { long y; mix((unsigned long)(unsigned long)(y = v_l)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { long y = v_l; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
static void from_ul(void)
{
    mix((unsigned long)(char)v_ul);
    mix((unsigned long)(char)(v_ul + 1));
    mix((unsigned long)(1 >= (char)v_ul));
    mix((unsigned long)((char)v_ul * 3 + (char)(v_ul >> 1)));
    { char x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { char x = (char)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((char)v_ul | 1))); }
    mix((unsigned long)(char)(unsigned long)(v_ul + 1));
    mix((unsigned long)(char)ret_ul());
    mix((unsigned long)(char)pass_ul((unsigned long)(v_c * 3)));
    mix((unsigned long)pass_c((char)ret_ul()));
    { unsigned long y; mix((unsigned long)(char)(y = v_ul)); mix((unsigned long)(char)y++); mix((unsigned long)(char)++y); mix((unsigned long)(char)(y += 3)); mix((unsigned long)(char)(y -= v_c)); mix((unsigned long)(char)-y); mix((unsigned long)(char)~y); }
    { unsigned long y = v_ul; char z[2] = { y, (char)(y + y) }; char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(signed char)v_ul);
    mix((unsigned long)(signed char)(v_ul + 1));
    mix((unsigned long)(1 >= (signed char)v_ul));
    mix((unsigned long)((signed char)v_ul * 3 + (signed char)(v_ul >> 1)));
    { signed char x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { signed char x = (signed char)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((signed char)v_ul | 1))); }
    mix((unsigned long)(signed char)(unsigned long)(v_ul + 1));
    mix((unsigned long)(signed char)ret_ul());
    mix((unsigned long)(signed char)pass_ul((unsigned long)(v_sc * 3)));
    mix((unsigned long)pass_sc((signed char)ret_ul()));
    { unsigned long y; mix((unsigned long)(signed char)(y = v_ul)); mix((unsigned long)(signed char)y++); mix((unsigned long)(signed char)++y); mix((unsigned long)(signed char)(y += 3)); mix((unsigned long)(signed char)(y -= v_sc)); mix((unsigned long)(signed char)-y); mix((unsigned long)(signed char)~y); }
    { unsigned long y = v_ul; signed char z[2] = { y, (signed char)(y + y) }; signed char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned char)v_ul);
    mix((unsigned long)(unsigned char)(v_ul + 1));
    mix((unsigned long)(1 >= (unsigned char)v_ul));
    mix((unsigned long)((unsigned char)v_ul * 3 + (unsigned char)(v_ul >> 1)));
    { unsigned char x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { unsigned char x = (unsigned char)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned char)v_ul | 1))); }
    mix((unsigned long)(unsigned char)(unsigned long)(v_ul + 1));
    mix((unsigned long)(unsigned char)ret_ul());
    mix((unsigned long)(unsigned char)pass_ul((unsigned long)(v_uc * 3)));
    mix((unsigned long)pass_uc((unsigned char)ret_ul()));
    { unsigned long y; mix((unsigned long)(unsigned char)(y = v_ul)); mix((unsigned long)(unsigned char)y++); mix((unsigned long)(unsigned char)++y); mix((unsigned long)(unsigned char)(y += 3)); mix((unsigned long)(unsigned char)(y -= v_uc)); mix((unsigned long)(unsigned char)-y); mix((unsigned long)(unsigned char)~y); }
    { unsigned long y = v_ul; unsigned char z[2] = { y, (unsigned char)(y + y) }; unsigned char* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(short)v_ul);
    mix((unsigned long)(short)(v_ul + 1));
    mix((unsigned long)(1 >= (short)v_ul));
    mix((unsigned long)((short)v_ul * 3 + (short)(v_ul >> 1)));
    { short x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { short x = (short)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((short)v_ul | 1))); }
    mix((unsigned long)(short)(unsigned long)(v_ul + 1));
    mix((unsigned long)(short)ret_ul());
    mix((unsigned long)(short)pass_ul((unsigned long)(v_s * 3)));
    mix((unsigned long)pass_s((short)ret_ul()));
    { unsigned long y; mix((unsigned long)(short)(y = v_ul)); mix((unsigned long)(short)y++); mix((unsigned long)(short)++y); mix((unsigned long)(short)(y += 3)); mix((unsigned long)(short)(y -= v_s)); mix((unsigned long)(short)-y); mix((unsigned long)(short)~y); }
    { unsigned long y = v_ul; short z[2] = { y, (short)(y + y) }; short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned short)v_ul);
    mix((unsigned long)(unsigned short)(v_ul + 1));
    mix((unsigned long)(1 >= (unsigned short)v_ul));
    mix((unsigned long)((unsigned short)v_ul * 3 + (unsigned short)(v_ul >> 1)));
    { unsigned short x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { unsigned short x = (unsigned short)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned short)v_ul | 1))); }
    mix((unsigned long)(unsigned short)(unsigned long)(v_ul + 1));
    mix((unsigned long)(unsigned short)ret_ul());
    mix((unsigned long)(unsigned short)pass_ul((unsigned long)(v_us * 3)));
    mix((unsigned long)pass_us((unsigned short)ret_ul()));
    { unsigned long y; mix((unsigned long)(unsigned short)(y = v_ul)); mix((unsigned long)(unsigned short)y++); mix((unsigned long)(unsigned short)++y); mix((unsigned long)(unsigned short)(y += 3)); mix((unsigned long)(unsigned short)(y -= v_us)); mix((unsigned long)(unsigned short)-y); mix((unsigned long)(unsigned short)~y); }
    { unsigned long y = v_ul; unsigned short z[2] = { y, (unsigned short)(y + y) }; unsigned short* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(int)v_ul);
    mix((unsigned long)(int)(v_ul + 1));
    mix((unsigned long)(1 >= (int)v_ul));
    mix((unsigned long)((int)v_ul * 3 + (int)(v_ul >> 1)));
    { int x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { int x = (int)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((int)v_ul | 1))); }
    mix((unsigned long)(int)(unsigned long)(v_ul + 1));
    mix((unsigned long)(int)ret_ul());
    mix((unsigned long)(int)pass_ul((unsigned long)(v_i * 3)));
    mix((unsigned long)pass_i((int)ret_ul()));
    { unsigned long y; mix((unsigned long)(int)(y = v_ul)); mix((unsigned long)(int)y++); mix((unsigned long)(int)++y); mix((unsigned long)(int)(y += 3)); mix((unsigned long)(int)(y -= v_i)); mix((unsigned long)(int)-y); mix((unsigned long)(int)~y); }
    { unsigned long y = v_ul; int z[2] = { y, (int)(y + y) }; int* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned)v_ul);
    mix((unsigned long)(unsigned)(v_ul + 1));
    mix((unsigned long)(1 >= (unsigned)v_ul));
    mix((unsigned long)((unsigned)v_ul * 3 + (unsigned)(v_ul >> 1)));
    { unsigned x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { unsigned x = (unsigned)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned)v_ul | 1))); }
    mix((unsigned long)(unsigned)(unsigned long)(v_ul + 1));
    mix((unsigned long)(unsigned)ret_ul());
    mix((unsigned long)(unsigned)pass_ul((unsigned long)(v_u * 3)));
    mix((unsigned long)pass_u((unsigned)ret_ul()));
    { unsigned long y; mix((unsigned long)(unsigned)(y = v_ul)); mix((unsigned long)(unsigned)y++); mix((unsigned long)(unsigned)++y); mix((unsigned long)(unsigned)(y += 3)); mix((unsigned long)(unsigned)(y -= v_u)); mix((unsigned long)(unsigned)-y); mix((unsigned long)(unsigned)~y); }
    { unsigned long y = v_ul; unsigned z[2] = { y, (unsigned)(y + y) }; unsigned* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(long)v_ul);
    mix((unsigned long)(long)(v_ul + 1));
    mix((unsigned long)(1 >= (long)v_ul));
    mix((unsigned long)((long)v_ul * 3 + (long)(v_ul >> 1)));
    { long x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { long x = (long)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((long)v_ul | 1))); }
    mix((unsigned long)(long)(unsigned long)(v_ul + 1));
    mix((unsigned long)(long)ret_ul());
    mix((unsigned long)(long)pass_ul((unsigned long)(v_l * 3)));
    mix((unsigned long)pass_l((long)ret_ul()));
    { unsigned long y; mix((unsigned long)(long)(y = v_ul)); mix((unsigned long)(long)y++); mix((unsigned long)(long)++y); mix((unsigned long)(long)(y += 3)); mix((unsigned long)(long)(y -= v_l)); mix((unsigned long)(long)-y); mix((unsigned long)(long)~y); }
    { unsigned long y = v_ul; long z[2] = { y, (long)(y + y) }; long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
    mix((unsigned long)(unsigned long)v_ul);
    mix((unsigned long)(unsigned long)(v_ul + 1));
    mix((unsigned long)(1 >= (unsigned long)v_ul));
    mix((unsigned long)((unsigned long)v_ul * 3 + (unsigned long)(v_ul >> 1)));
    { unsigned long x = v_ul; x += v_ul; mix((unsigned long)x); mix((unsigned long)(x < v_ul)); mix((unsigned long)-x); }
    { unsigned long x = (unsigned long)v_ul; unsigned long y = (unsigned long)x; mix((unsigned long)(x == y)); mix((unsigned long)(x / ((unsigned long)v_ul | 1))); }
    mix((unsigned long)(unsigned long)(unsigned long)(v_ul + 1));
    mix((unsigned long)(unsigned long)ret_ul());
    mix((unsigned long)(unsigned long)pass_ul((unsigned long)(v_ul * 3)));
    mix((unsigned long)pass_ul((unsigned long)ret_ul()));
    { unsigned long y; mix((unsigned long)(unsigned long)(y = v_ul)); mix((unsigned long)(unsigned long)y++); mix((unsigned long)(unsigned long)++y); mix((unsigned long)(unsigned long)(y += 3)); mix((unsigned long)(unsigned long)(y -= v_ul)); mix((unsigned long)(unsigned long)-y); mix((unsigned long)(unsigned long)~y); }
    { unsigned long y = v_ul; unsigned long z[2] = { y, (unsigned long)(y + y) }; unsigned long* q = z; mix((unsigned long)(q[0] + q[1])); mix((unsigned long)(q[0] < q[1])); mix((unsigned long)(*q >> 1)); mix((unsigned long)(y ? *q : q[1])); }
}
int main(void)
{
    v_c = (char)(0);
    v_sc = (signed char)(0);
    v_uc = (unsigned char)(0);
    v_s = (short)(0);
    v_us = (unsigned short)(0);
    v_i = (int)(0);
    v_u = (unsigned)(0);
    v_l = (long)(0);
    v_ul = (unsigned long)(0);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "0", h);
    v_c = (char)(1);
    v_sc = (signed char)(1);
    v_uc = (unsigned char)(1);
    v_s = (short)(1);
    v_us = (unsigned short)(1);
    v_i = (int)(1);
    v_u = (unsigned)(1);
    v_l = (long)(1);
    v_ul = (unsigned long)(1);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "1", h);
    v_c = (char)(-1);
    v_sc = (signed char)(-1);
    v_uc = (unsigned char)(-1);
    v_s = (short)(-1);
    v_us = (unsigned short)(-1);
    v_i = (int)(-1);
    v_u = (unsigned)(-1);
    v_l = (long)(-1);
    v_ul = (unsigned long)(-1);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-1", h);
    v_c = (char)(100);
    v_sc = (signed char)(100);
    v_uc = (unsigned char)(100);
    v_s = (short)(100);
    v_us = (unsigned short)(100);
    v_i = (int)(100);
    v_u = (unsigned)(100);
    v_l = (long)(100);
    v_ul = (unsigned long)(100);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "100", h);
    v_c = (char)(-100);
    v_sc = (signed char)(-100);
    v_uc = (unsigned char)(-100);
    v_s = (short)(-100);
    v_us = (unsigned short)(-100);
    v_i = (int)(-100);
    v_u = (unsigned)(-100);
    v_l = (long)(-100);
    v_ul = (unsigned long)(-100);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-100", h);
    v_c = (char)(127);
    v_sc = (signed char)(127);
    v_uc = (unsigned char)(127);
    v_s = (short)(127);
    v_us = (unsigned short)(127);
    v_i = (int)(127);
    v_u = (unsigned)(127);
    v_l = (long)(127);
    v_ul = (unsigned long)(127);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "127", h);
    v_c = (char)(128);
    v_sc = (signed char)(128);
    v_uc = (unsigned char)(128);
    v_s = (short)(128);
    v_us = (unsigned short)(128);
    v_i = (int)(128);
    v_u = (unsigned)(128);
    v_l = (long)(128);
    v_ul = (unsigned long)(128);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "128", h);
    v_c = (char)(200);
    v_sc = (signed char)(200);
    v_uc = (unsigned char)(200);
    v_s = (short)(200);
    v_us = (unsigned short)(200);
    v_i = (int)(200);
    v_u = (unsigned)(200);
    v_l = (long)(200);
    v_ul = (unsigned long)(200);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "200", h);
    v_c = (char)(255);
    v_sc = (signed char)(255);
    v_uc = (unsigned char)(255);
    v_s = (short)(255);
    v_us = (unsigned short)(255);
    v_i = (int)(255);
    v_u = (unsigned)(255);
    v_l = (long)(255);
    v_ul = (unsigned long)(255);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "255", h);
    v_c = (char)(256);
    v_sc = (signed char)(256);
    v_uc = (unsigned char)(256);
    v_s = (short)(256);
    v_us = (unsigned short)(256);
    v_i = (int)(256);
    v_u = (unsigned)(256);
    v_l = (long)(256);
    v_ul = (unsigned long)(256);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "256", h);
    v_c = (char)(-129);
    v_sc = (signed char)(-129);
    v_uc = (unsigned char)(-129);
    v_s = (short)(-129);
    v_us = (unsigned short)(-129);
    v_i = (int)(-129);
    v_u = (unsigned)(-129);
    v_l = (long)(-129);
    v_ul = (unsigned long)(-129);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-129", h);
    v_c = (char)(32767);
    v_sc = (signed char)(32767);
    v_uc = (unsigned char)(32767);
    v_s = (short)(32767);
    v_us = (unsigned short)(32767);
    v_i = (int)(32767);
    v_u = (unsigned)(32767);
    v_l = (long)(32767);
    v_ul = (unsigned long)(32767);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "32767", h);
    v_c = (char)(32768);
    v_sc = (signed char)(32768);
    v_uc = (unsigned char)(32768);
    v_s = (short)(32768);
    v_us = (unsigned short)(32768);
    v_i = (int)(32768);
    v_u = (unsigned)(32768);
    v_l = (long)(32768);
    v_ul = (unsigned long)(32768);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "32768", h);
    v_c = (char)(-32768);
    v_sc = (signed char)(-32768);
    v_uc = (unsigned char)(-32768);
    v_s = (short)(-32768);
    v_us = (unsigned short)(-32768);
    v_i = (int)(-32768);
    v_u = (unsigned)(-32768);
    v_l = (long)(-32768);
    v_ul = (unsigned long)(-32768);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-32768", h);
    v_c = (char)(40000);
    v_sc = (signed char)(40000);
    v_uc = (unsigned char)(40000);
    v_s = (short)(40000);
    v_us = (unsigned short)(40000);
    v_i = (int)(40000);
    v_u = (unsigned)(40000);
    v_l = (long)(40000);
    v_ul = (unsigned long)(40000);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "40000", h);
    v_c = (char)(65535);
    v_sc = (signed char)(65535);
    v_uc = (unsigned char)(65535);
    v_s = (short)(65535);
    v_us = (unsigned short)(65535);
    v_i = (int)(65535);
    v_u = (unsigned)(65535);
    v_l = (long)(65535);
    v_ul = (unsigned long)(65535);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "65535", h);
    v_c = (char)(65536);
    v_sc = (signed char)(65536);
    v_uc = (unsigned char)(65536);
    v_s = (short)(65536);
    v_us = (unsigned short)(65536);
    v_i = (int)(65536);
    v_u = (unsigned)(65536);
    v_l = (long)(65536);
    v_ul = (unsigned long)(65536);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "65536", h);
    v_c = (char)(-65537);
    v_sc = (signed char)(-65537);
    v_uc = (unsigned char)(-65537);
    v_s = (short)(-65537);
    v_us = (unsigned short)(-65537);
    v_i = (int)(-65537);
    v_u = (unsigned)(-65537);
    v_l = (long)(-65537);
    v_ul = (unsigned long)(-65537);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-65537", h);
    v_c = (char)(2147483647);
    v_sc = (signed char)(2147483647);
    v_uc = (unsigned char)(2147483647);
    v_s = (short)(2147483647);
    v_us = (unsigned short)(2147483647);
    v_i = (int)(2147483647);
    v_u = (unsigned)(2147483647);
    v_l = (long)(2147483647);
    v_ul = (unsigned long)(2147483647);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "2147483647", h);
    v_c = (char)(2147483648u);
    v_sc = (signed char)(2147483648u);
    v_uc = (unsigned char)(2147483648u);
    v_s = (short)(2147483648u);
    v_us = (unsigned short)(2147483648u);
    v_i = (int)(2147483648u);
    v_u = (unsigned)(2147483648u);
    v_l = (long)(2147483648u);
    v_ul = (unsigned long)(2147483648u);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "2147483648u", h);
    v_c = (char)(-2147483647-1);
    v_sc = (signed char)(-2147483647-1);
    v_uc = (unsigned char)(-2147483647-1);
    v_s = (short)(-2147483647-1);
    v_us = (unsigned short)(-2147483647-1);
    v_i = (int)(-2147483647-1);
    v_u = (unsigned)(-2147483647-1);
    v_l = (long)(-2147483647-1);
    v_ul = (unsigned long)(-2147483647-1);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-2147483647-1", h);
    v_c = (char)(4294967295u);
    v_sc = (signed char)(4294967295u);
    v_uc = (unsigned char)(4294967295u);
    v_s = (short)(4294967295u);
    v_us = (unsigned short)(4294967295u);
    v_i = (int)(4294967295u);
    v_u = (unsigned)(4294967295u);
    v_l = (long)(4294967295u);
    v_ul = (unsigned long)(4294967295u);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "4294967295u", h);
    v_c = (char)(4294967296l);
    v_sc = (signed char)(4294967296l);
    v_uc = (unsigned char)(4294967296l);
    v_s = (short)(4294967296l);
    v_us = (unsigned short)(4294967296l);
    v_i = (int)(4294967296l);
    v_u = (unsigned)(4294967296l);
    v_l = (long)(4294967296l);
    v_ul = (unsigned long)(4294967296l);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "4294967296l", h);
    v_c = (char)(-4294967297l);
    v_sc = (signed char)(-4294967297l);
    v_uc = (unsigned char)(-4294967297l);
    v_s = (short)(-4294967297l);
    v_us = (unsigned short)(-4294967297l);
    v_i = (int)(-4294967297l);
    v_u = (unsigned)(-4294967297l);
    v_l = (long)(-4294967297l);
    v_ul = (unsigned long)(-4294967297l);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-4294967297l", h);
    v_c = (char)(9223372036854775807l);
    v_sc = (signed char)(9223372036854775807l);
    v_uc = (unsigned char)(9223372036854775807l);
    v_s = (short)(9223372036854775807l);
    v_us = (unsigned short)(9223372036854775807l);
    v_i = (int)(9223372036854775807l);
    v_u = (unsigned)(9223372036854775807l);
    v_l = (long)(9223372036854775807l);
    v_ul = (unsigned long)(9223372036854775807l);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "9223372036854775807l", h);
    v_c = (char)(-9223372036854775807l-1);
    v_sc = (signed char)(-9223372036854775807l-1);
    v_uc = (unsigned char)(-9223372036854775807l-1);
    v_s = (short)(-9223372036854775807l-1);
    v_us = (unsigned short)(-9223372036854775807l-1);
    v_i = (int)(-9223372036854775807l-1);
    v_u = (unsigned)(-9223372036854775807l-1);
    v_l = (long)(-9223372036854775807l-1);
    v_ul = (unsigned long)(-9223372036854775807l-1);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "-9223372036854775807l-1", h);
    v_c = (char)(0xfedcba9876543210ul);
    v_sc = (signed char)(0xfedcba9876543210ul);
    v_uc = (unsigned char)(0xfedcba9876543210ul);
    v_s = (short)(0xfedcba9876543210ul);
    v_us = (unsigned short)(0xfedcba9876543210ul);
    v_i = (int)(0xfedcba9876543210ul);
    v_u = (unsigned)(0xfedcba9876543210ul);
    v_l = (long)(0xfedcba9876543210ul);
    v_ul = (unsigned long)(0xfedcba9876543210ul);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "0xfedcba9876543210ul", h);
    v_c = (char)(0x8000000080008080ul);
    v_sc = (signed char)(0x8000000080008080ul);
    v_uc = (unsigned char)(0x8000000080008080ul);
    v_s = (short)(0x8000000080008080ul);
    v_us = (unsigned short)(0x8000000080008080ul);
    v_i = (int)(0x8000000080008080ul);
    v_u = (unsigned)(0x8000000080008080ul);
    v_l = (long)(0x8000000080008080ul);
    v_ul = (unsigned long)(0x8000000080008080ul);
    h = 0; from_c(); from_sc(); from_uc(); from_s(); from_us(); from_i(); from_u(); from_l(); from_ul(); printf("%s %lx\n", "0x8000000080008080ul", h);
    return 0;
}
