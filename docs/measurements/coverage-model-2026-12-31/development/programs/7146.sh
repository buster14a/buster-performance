# issue: 7146
# on: cc O2
# what: pause, fence, cache-line and MXCSR intrinsics become undefined external calls
. "$LIB"
cat > a.c <<'E'
#include <x86intrin.h>
void p(void){ _mm_pause(); }
void lf(void){ _mm_lfence(); }
void mf(void){ _mm_mfence(); }
void sf(void){ _mm_sfence(); }
void clf(void *p){ _mm_clflush(p); }
unsigned gc(void){ return _mm_getcsr(); }
void sc(unsigned x){ _mm_setcsr(x); }
E
undefined_like_clang a.c
