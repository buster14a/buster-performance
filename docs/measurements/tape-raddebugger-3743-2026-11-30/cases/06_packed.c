#pragma pack(push, 1)
typedef struct { unsigned char type : 3; unsigned char vis : 2; unsigned char act : 3; unsigned short count : 12; unsigned char size[3]; unsigned char et : 4; signed int sv : 20; unsigned char last; } Def;
typedef struct { unsigned char a : 7; unsigned short b : 14; unsigned short c : 3; unsigned char pad; } Odd;
typedef union { unsigned char enc : 4; struct { unsigned char t : 2; unsigned short r : 9; } reg; } U;
typedef struct { char c; long long l; short s; } Tight;
#pragma pack(pop)
struct Late { int events; long long data; } __attribute__((__packed__));
static const Def table[2] = { { 5, 2, 7, 4000, { 1, 2, 3 }, 9, -12345, 77 }, { 1, 1, 1, 1, { 4, 5, 6 }, 15, 500000, 1 } };
long run(long x)
{
    Def d = table[x & 1];
    d.count = (unsigned short)(2049 + x); d.sv = -7 * (int)x; d.vis = 3;
    Odd o = { 100, 9999, 5, 0 };
    o.b += (unsigned short)x;
    U u; u.reg.r = 300; u.reg.t = 2;
    struct Late late = { 3, x };
    Tight t = { 1, x, 2 };
    long r = (long)sizeof(Def) * 1000 + (long)sizeof(Odd) * 100 + (long)sizeof(U) * 10 + (long)sizeof(Tight) + (long)sizeof(struct Late) * 10000;
    r += d.type + d.vis * 2 + d.act * 3 + d.count * 5 + d.sv * 7 + d.et * 11 + d.last * 13 + o.a + o.b * 3 + o.c * 5 + u.enc + u.reg.t * 7 + u.reg.r;
    r += late.data * 17 + t.l * 19 + (long)((char*)&t.s - (char*)&t) + (long)((char*)&late.data - (char*)&late) * 23;
    return r;
}
