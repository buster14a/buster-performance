// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// -DT=_Float16 or -DT=__bf16. Only USE=0 avoids a use of this unsupported type.
#ifdef HEADERS
#include <emmintrin.h>
#endif
typedef T Half;
extern int read_half(Half);
struct Sample { int n; Half value; };
static inline Half convert(Half x)
{
    return x;
}

#if USE == 0
int f(void) { return 1; }
#elif USE == 1
int f(void) { return read_half(1.0f); }
#elif USE == 2
void *f(void) { return (void *)&read_half; }
#elif USE == 3
int f(struct Sample *s) { return (int)s->value; }
#elif USE == 4
int f(void) { return (int)convert(2.0f); }
#elif USE == 5
int f(void) { return (int)sizeof(struct Sample); }
#elif USE == 6
Half f(Half x) { return x; }
#endif
