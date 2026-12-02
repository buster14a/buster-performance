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
#define OCT 017
#define UNS 7u
#define LL 5LL
#define EMPTY 
#define PAREN (2)
#define SUM 1 + 1
#define ALIAS ONE
#define NEG -1
#define FLT 1.5
#define STR "s"
#define F(x) x
#define G() 1
#if !!LL >= 2
long v0 = 1;
#elif UNDEFINED(1) &0| 1U| defined ( SYS_SUM ) && !0x7fffffffffffffff
long v0 = 100;
#elif !!defined int - 1.0  ||  LL <=__STDC__
long v0 = 200;
#else
long v0 = 1000;
#endif
#if !!defined(LL)||defined BIG||!!defined sizeof&&! __GNUC__
long v1 = 2;
#elif !__x86_64__ & !G
long v1 = 101;
#elif defined \
 *0  &&  !LL | !defined(ZERO)
long v1 = 201;
#else
long v1 = 1001;
#endif
long run(void)
{
    return 0 + v0 + v1;
}
