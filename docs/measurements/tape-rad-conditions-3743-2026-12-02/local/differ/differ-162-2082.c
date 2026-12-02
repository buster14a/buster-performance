/* defs.h:
#define SYS_ONE 1 /* one * /
#define SYS_ZERO 0
#define SYS_BIG 0x7fffffffL
#define SYS_SUM (1 + 2)
*/
#include <defs.h>
#define ONE 1
#define ZERO 0
#define BIG 199901L
#define HEX 0x1F
#define UNS 7u
#define LL 5LL
#define PAREN (2)
#define SUM 1 + 1
#define NEG -1
#define HUGE 18446744073709551615u
#define CHR 'a'
#define STR "s"
#define F(x) x
#define G() 1
#if !!9223372036854775807 !=0x7fffffffffffffff
long v0 = 1;
#elif ! SYS_ZERO&&defined __GNUC__ |9223372036854775808
long v0 = 100;
#elif F(1)!= __STDC_VERSION__|!! defined SYS_ONE > 1
long v0 = 200;
#else
long v0 = 1000;
#endif
long run(void)
{
    return 0 + v0;
}
