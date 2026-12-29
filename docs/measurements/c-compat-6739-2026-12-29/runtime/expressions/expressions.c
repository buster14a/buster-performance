// Linux x86-64 GNU17. Ordinary C expressions select any required helper.
#if BUSTER_CASE >= 1 && BUSTER_CASE <= 8
typedef __int128 I;
typedef unsigned __int128 U;
static volatile I value = -((I)1 << 100) - 5;
static volatile I divisor = 16;
static volatile U uvalue = ((U)1 << 127) + 7;
static volatile U udivisor = 32;
int main(void)
{
#if BUSTER_CASE == 1
    return value / divisor != -((I)1 << 96);
#elif BUSTER_CASE == 2
    return value % divisor != -5;
#elif BUSTER_CASE == 3
    return uvalue / udivisor != ((U)1 << 122);
#elif BUSTER_CASE == 4
    return uvalue % udivisor != 7;
#elif BUSTER_CASE == 5
    return (double)value != -0x1p100;
#elif BUSTER_CASE == 6
    return (double)uvalue != 0x1p127;
#elif BUSTER_CASE == 7
    volatile double a = -0x1p102;
    return (I)a != -((I)1 << 102);
#elif BUSTER_CASE == 8
    volatile double a = 0x1p127;
    return (U)a != ((U)1 << 127);
#endif
}
#elif BUSTER_CASE >= 9 && BUSTER_CASE <= 16
typedef __float128 Q;
static volatile Q x = 6.0;
static volatile Q y = -2.0;
int main(void)
{
#if BUSTER_CASE == 9
    return x + y != (Q)4;
#elif BUSTER_CASE == 10
    return x - y != (Q)8;
#elif BUSTER_CASE == 11
    return x * y != (Q)-12;
#elif BUSTER_CASE == 12
    return x / y != (Q)-3;
#elif BUSTER_CASE == 13
    volatile double a = -0x1.0000000000001p3;
    return (Q)a != (Q)-0x1.0000000000001p3;
#elif BUSTER_CASE == 14
    return (double)x != 6.0;
#elif BUSTER_CASE == 15
    volatile __int128 a = ((__int128)1 << 100) + 1;
    return (Q)a - (Q)0x1p100 != (Q)1;
#elif BUSTER_CASE == 16
    volatile Q a = (Q)0x1p100;
    return (__int128)(a + (Q)1) != (((__int128)1 << 100) + 1);
#endif
}
#elif BUSTER_CASE >= 17 && BUSTER_CASE <= 22
#if BUSTER_CASE == 17 || BUSTER_CASE == 18
typedef float _Complex Z;
#elif BUSTER_CASE == 19 || BUSTER_CASE == 20
typedef double _Complex Z;
#else
typedef long double _Complex Z;
#endif
int main(void)
{
    volatile Z a = 3 + 4.0i;
    volatile Z b = 1 - 1.0i;
#if BUSTER_CASE % 2 == 1
    Z result = a * b;
    return __real__ result != 7 || __imag__ result != 1;
#else
    Z result = a / b;
    return __real__ result != -0.5 || __imag__ result != 3.5;
#endif
}
#elif BUSTER_CASE >= 23 && BUSTER_CASE <= 26
int main(void)
{
    volatile _Float16 a = 1.5;
#if BUSTER_CASE == 23
    return (float)a != 1.5f;
#elif BUSTER_CASE == 24
    volatile float b = 1.25f;
    return (_Float16)b != (_Float16)1.25;
#elif BUSTER_CASE == 25
    return (__float128)a != (__float128)1.5;
#else
    volatile __float128 b = 1.25;
    return (_Float16)b != (_Float16)1.25;
#endif
}
#else
#error "define BUSTER_CASE as 1..26"
#endif
