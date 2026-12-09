#include "h.h"
const char *b(void)
{
#ifdef FAST
    return "FAST still defined";
#else
    return "undefined";
#endif
}
/* padding so that this unit is the larger one and is compiled first ..................................................................................... */
