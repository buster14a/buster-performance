#define GET first
#include <walk.h>
#undef GET
#define GET second
#include "common/walk.h"
int f(void) { return first() + second(); }
