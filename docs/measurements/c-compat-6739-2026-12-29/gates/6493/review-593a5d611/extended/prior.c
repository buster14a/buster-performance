#define GET first
#include "common/walk.h"
#undef GET
#define GET second
#include <delegate.h>
int f(void) { return first() + second(); }
