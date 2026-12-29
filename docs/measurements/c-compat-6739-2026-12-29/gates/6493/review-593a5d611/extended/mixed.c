enum { start = sizeof(void) };
#define FUNC a
#include <repeat.h>
#undef FUNC
#define FUNC b
#include "common/repeat.h"
static unsigned tail(void) { return (unsigned)sizeof(void); }
int f(void) { return start + a() + b() + tail(); }
