#define FUNC a
#include <repeat.h>
#undef FUNC
#define FUNC b
#include "common/repeat.h"
#undef FUNC
#define FUNC c
#include <repeat.h>
#undef FUNC
#define FUNC d
#include "common/repeat.h"
int f(void) { return a() + b() + c() + d(); }
