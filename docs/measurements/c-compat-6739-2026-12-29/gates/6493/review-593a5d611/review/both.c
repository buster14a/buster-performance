#define FUNC first
#include "common/repeat.h"
#undef FUNC
#define FUNC second
#include "common/repeat.h"
unsigned called(void) { return first() + second(); }
