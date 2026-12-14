/* defs.h:
#define SYS_ONE 1 /* one * /
#define SYS_ZERO 0
#define SYS_BIG 0x7fffffffL
#define SYS_SUM (1 + 2)
#if  UNS== SYS_SUM || !__GNUC__  &&  !!nothing_here
#define SYS_PICK 1
#elif !!5LL> 3L || defined	UNS||defined ( LL )
#define SYS_PICK 2
#else
#define SYS_PICK 3
#endif
*/
#include <defs.h>
#define ONE 1
#define ZERO 0
#define OCT 017
#define UNS 7u
#define LL 5LL
#define EMPTY 
#define PAREN (2)
#define SUM 1 + 1
#define NEG -1
#define HUGE 18446744073709551615u
#define CHR 'a'
#define FLT 1.5
#define STR "s"
#define F(x) x
#define G() 1
long sys_pick = SYS_PICK;
#if !(F)||__x86_64__
long v0 = 1;
#else
long v0 = 1000;
#endif
long run(void)
{
    return 0 + v0;
}
