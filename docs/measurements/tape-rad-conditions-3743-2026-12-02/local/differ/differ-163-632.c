/* defs.h:
#define SYS_ONE 1 /* one * /
#define SYS_ZERO 0
#define SYS_BIG 0x7fffffffL
#define SYS_SUM (1 + 2)
#if !!0X1f<= 1
#define SYS_PICK 1
#elif  sizeof && !! int  &&   defined ( PAREN ) & !! SYS_ONE
#define SYS_PICK 2
#else
#define SYS_PICK 3
#endif
*/
#include <defs.h>
#define ONE 1
#define ZERO 0
#define HEX 0x1F
#define OCT 017
#define UNS 7u
#define LL 5LL
#define EMPTY 
#define PAREN (2)
#define ALIAS ONE
#define NEG -1
#define HUGE 18446744073709551615u
#define STR "s"
#define F(x) x
#define G() 1
long sys_pick = SYS_PICK;
#if ! 0X1f >=4ll &&  UNDEFINED >>2
long v0 = 1;
#else
long v0 = 1000;
#endif
long run(void)
{
    return 0 + v0;
}
