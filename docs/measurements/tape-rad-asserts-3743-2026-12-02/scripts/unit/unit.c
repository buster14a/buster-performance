#line 1 "unit.c"
static unsigned long acc;
static long hits;
static void note(const char* e, const char* f, unsigned l)
{
    for (const char* p = e; *p != 0; p++)
    {
        acc = acc * 31u + (unsigned char)*p;
    }
    for (const char* p = f; *p != 0; p++)
    {
        acc = acc * 37u + (unsigned char)*p;
    }
    acc = acc * 41u + l;
    hits += 1;
}
#define MY_ASSERT(expr) ((void) sizeof ((expr) ? 1 : 0), __extension__ ({ if (expr) ; else note (#expr, __FILE__, __LINE__); }))
#define ISO_ASSERT(expr) ((expr) ? (void) (0) : note (#expr, __FILE__, __LINE__))
#define ZA(c) MY_ASSERT(c)
#define ZI(c) ISO_ASSERT(c)
#define AV(...) ((__VA_ARGS__) ? (void) 0 : note (#__VA_ARGS__, __FILE__, __LINE__))
#define HERE(x) note ("", __FILE__, __LINE__ + (x))
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define PL(c) note (#c, "", (unsigned) XCAT(0x, __LINE__))
#define ONE 1
#include <lazy.h>
#include <lazy_big.h>
#if SYS_ONE
#define SEEN 1
#endif
long run(long x)
{
    SYS_ASSERT(x < 0);
    ZA(x > 100);
    ZA( x   ==
        7 );
    ZA("a \"quoted\" \\ string"[0] == 'b');
    ZA('\'' == x);
    ZA(x /* a comment */ + 1 == 0);
    ZA(x == ONE);
    ZA(x == SYS_ONE);
    ZA(x \
       > 1000);
    ZA(x > 1001 \
      );
    ZI(x < 0);
    ZI(x == 6 ||
       x == 7
      );
    AV((void) 0, x + 1 == 0);
    HERE(2);
    PL(x < 0);
    big_check(x);
#line 500 "other.c"
    ZA(x < -1);
    ZI(x < -2);
#undef ZA
#define ZA(c) ISO_ASSERT(c && 1)
    ZA(x < 3);
    return (long) (acc % 1000000007u) + hits + SEEN;
}
