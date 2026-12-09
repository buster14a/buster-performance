#define FAST 1
#include "h.h"
const char *a(void)
{
#ifdef FAST
    return "FAST still defined";
#else
    return "undefined";
#endif
}
