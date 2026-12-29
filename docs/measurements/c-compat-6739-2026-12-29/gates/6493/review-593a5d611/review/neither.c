#define FUNC first
#include <repeat.h>
#undef FUNC
#define FUNC second
#include <repeat.h>
unsigned called(void) { return first() + second(); }
