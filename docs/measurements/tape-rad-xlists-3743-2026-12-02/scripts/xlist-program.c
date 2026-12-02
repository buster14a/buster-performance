#define ONE 1
#define REGS(X) X(AL, 1, 8) X(CL, 2, 8) X(DL, 3, 8) X(BL, 4, 8) X(AX, 5, 16) X(CX, 6, 16) X(EAX, 7, 32) X(RAX, 8, 64) \
    X(NEST, (9), 8) X(SUM, 5 + 5, 8) X(BIG, 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1 + 1, 8) X(MAC, ONE + 11, 8) \
    X(Nxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx, 13, 1) X(Nyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy, 14, 2) X(Nzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz, 15, 4) X(LAST, 16, 128)
enum E
{
#define X(N, C, B) E_##N = C,
    REGS(X)
#undef X
};
static long bits(int r)
{
    switch (r)
    {
#define X(N, C, B) case E_##N: return B;
        REGS(X)
#undef X
    }
    return 0;
}
#define CAT(a, b) a##b
#define TYPES(X) X(in, t) X(lo, ng) X(sh, ort) X(ch, ar) X(dou, ble)
#define X(a, b) static CAT(a, b) v_##a##b##_##a = sizeof(CAT(a, b));
TYPES(X)
#undef X
#define VLIST(X) X(1, 2, 3) X(4, 5) X(6) X(7, 8)
#define X(first, ...) + first
static long vsum = 0 VLIST(X);
#undef X
#define PAREN(X) (X(1, 2) + X(3, 4))
#define X(a, b) ((a) - (b) * 10)
static long paren = PAREN(X) + PAREN(X) + PAREN(X);
#undef X
#define ZLIST(X) X() X() X() X()
#define X() + 1
static long zsum = 0 ZLIST(X);
#undef X
long run(long v)
{
    return bits(E_RAX) * 1000 + bits(E_SUM) + bits(E_Nzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz) + bits(E_Nyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy) + bits(E_Nxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx) + E_NEST * 100 + E_BIG + E_MAC + E_LAST
           + v_int_in + v_long_lo + v_short_sh + v_char_ch * 7 + v_double_dou * 3 + vsum + zsum * 10000 + paren * 1000000 + v;
}
